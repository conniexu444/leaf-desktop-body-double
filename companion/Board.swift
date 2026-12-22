import Foundation
import Darwin

typealias JSON = [String: Any]
typealias Completion = (Bool) -> Void

/// Only this class owns the USB connection. One request in flight at a time
/// bounds memory on the microcontroller, even when a whole calendar changes.
final class Board {
    private struct Packet {
        let number: Int
        let body: String
        let reply: Completion
    }
    private let path = Bundle.main.object(forInfoDictionaryKey: "LeafUSBPort") as? String ?? ""
    private var fd: Int32 = -1
    private var source: DispatchSourceRead?
    private var buffer = Data()
    private var queue: [Packet] = []
    private var sequence = 0
    private var active: Packet?
    private var lastSend = Date.distantPast
    private var lastOpen = Date.distantPast
    private var lastStatus = Date.distantPast
    private var uptime = 0
    private var values: JSON = [:]
    private(set) var connected = false
    var onConnect: () -> Void = {}
    var onChange: () -> Void = {}

    func status() -> JSON {
        var state = values
        state["connected"] = connected
        state["lag"] = max(0,Int(-lastStatus.timeIntervalSinceNow*1000))
        return state
    }

    func maintain() {
        if fd < 0 {
            if lastOpen.timeIntervalSinceNow < -3 { openDevice() }
        } else if active != nil && lastSend.timeIntervalSinceNow < -3 {
            disconnect()
        } else if active == nil && lastStatus.timeIntervalSinceNow < -4 {
            send("status")
        }
    }

    private func openDevice() {
        lastOpen = Date()
        let handle = Darwin.open(path, O_RDWR | O_NOCTTY | O_NONBLOCK)
        guard handle >= 0 else { return }
        var settings = termios()
        guard tcgetattr(handle,&settings)==0 else {Darwin.close(handle);return}
        cfmakeraw(&settings)
        settings.c_cflag = tcflag_t(CLOCAL | CREAD | CS8)
        cfsetspeed(&settings,speed_t(B115200))
        guard tcsetattr(handle,TCSANOW,&settings)==0 else {Darwin.close(handle);return}
        fd = handle
        let reader = DispatchSource.makeReadSource(fileDescriptor:handle,queue:.main)
        reader.setEventHandler { [weak self] in self?.receive() }
        reader.setCancelHandler { Darwin.close(handle) }
        source = reader
        reader.resume()
        send("status")
    }

    func disconnect() {
        source?.cancel()
        source = nil
        fd = -1
        connected = false
        buffer.removeAll()
        let jobs = [active].compactMap{$0} + queue
        active = nil
        queue.removeAll()
        jobs.forEach{$0.reply(false)}
        onChange()
    }

    func send(_ command: String, reply: @escaping Completion = {_ in}) {
        guard fd >= 0,queue.count<72 else {reply(false);return}
        sequence += 1
        let request = Packet(number:sequence,body:"@\(sequence) \(command)\n",reply:reply)
        queue.append(request)
        processNext()
    }

    private func processNext() {
        guard active == nil, !queue.isEmpty, fd >= 0 else {return}
        let job = queue.removeFirst()
        active = job
        lastSend = Date()
        write(Data(job.body.utf8), job.number)
    }
    private func write(_ bytes: Data,_ id: Int) {
        guard active?.number==id else { return }
        let n = bytes.withUnsafeBytes { Darwin.write(fd,$0.baseAddress,bytes.count) }
        if n<0 && errno != EAGAIN && errno != EINTR { disconnect();return }
        if n < bytes.count {
            DispatchQueue.main.asyncAfter(deadline:.now()+0.025) { [weak self] in
                self?.write(Data(bytes.dropFirst(max(0,n))),id)
            }
        }
    }

    private func receive() {
        var bytes = [UInt8](repeating:0,count:4096)
        let n = Darwin.read(fd,&bytes,bytes.count)
        if n<0 && (errno==EAGAIN || errno==EINTR) {return}
        guard n>0 else {disconnect();return}
        buffer.append(contentsOf:bytes.prefix(n))
        while let index=buffer.firstIndex(of:10) {
            let line=String(decoding:buffer[..<index],as:UTF8.self)
            buffer.removeSubrange(...index)
            if line.hasPrefix("! ") {
                NSLog("Leaf %@",line)
                if line.contains("touch.") || line.contains("finished") || line.contains("drink.") || line.contains("break.") || line.contains("pair.") || line.contains("activity.") {
                    send("status")
                }
            }
            guard let job=active,line.hasPrefix("=\(job.number) ") else {continue}
            let fields=line.dropFirst().split(whereSeparator:{$0.isWhitespace}).compactMap{Int($0)}
            guard [15,19,20,22].contains(fields.count) else {continue}
            let becameReady = !connected || fields[2]<uptime
            connected = true
            uptime = fields[2]
            lastStatus = Date()
            values = ["ms":uptime,"phase":fields[3],"total":fields[4],"left":fields[5],
                      "action":fields[6],"age":fields[7],"sign":fields[8]==1,
                      "pairing":fields[9]==1,"planned":fields[10],"frames":fields[11],
                      "page":fields[12],"half":fields[13],"preset":fields[14]]
            if fields.count>=19 {
                values["water"]=fields[15]
                values["due"]=fields[16]
                values["thirsty"]=fields[17]==1
                values["flowers"]=fields[18]
            }
            if fields.count>=20 {values["activity"]=fields[19]}
            if fields.count==22 {
                values["breaks"]=fields[20]
                values["breakDue"]=fields[21]
            }
            active = nil
            if becameReady {onConnect();onChange()}
            job.reply(fields[1]==1)
            processNext()
        }
        if buffer.count>8192 {buffer.removeAll()}
    }
}
