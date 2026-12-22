import AppKit
import CoreImage

func pairingImage(_ url:String) -> String {
    guard let generator=CIFilter(name:"CIQRCodeGenerator") else {return ""}
    generator.setValue(Data(url.utf8),forKey:"inputMessage")
    generator.setValue("M",forKey:"inputCorrectionLevel")
    guard let qr=generator.outputImage?.transformed(by:CGAffineTransform(scaleX:8,y:8)),
          let image=CIContext().createCGImage(qr,from:qr.extent),
          let png=NSBitmapImageRep(cgImage:image).representation(using:.png,properties:[:]) else {return ""}
    return "data:image/png;base64,"+png.base64EncodedString()
}

final class Companion:NSObject,NSApplicationDelegate {
    let prefs=UserDefaults.standard
    let board=Board()
    let sky=Sky()
    lazy var calendar=CalendarLink(board:board)
    private var service:Server?
    private var menuIcon:NSStatusItem!
    private var maintenance:Timer?
    private var nextClock=Date.distantPast
    private var address=wifiAddress()
    private var listening=true
    private var secret=UserDefaults.standard.string(forKey:"key") ?? UUID().uuidString.replacingOccurrences(of:"-",with:"")
    private var pairURL:String? {address.map{"http://\($0):\(port)/#\(secret)"}}
    private var light:Int {prefs.integer(forKey:"brightness")}
    private var rotation:Int {prefs.integer(forKey:"rotation")}

    func applicationDidFinishLaunching(_ notification:Notification) {
        prefs.register(defaults:["brightness":82,"rotation":0])
        prefs.set(secret,forKey:"key")
        menuIcon=NSStatusBar.system.statusItem(withLength:NSStatusItem.squareLength)
        menuIcon.button?.image=NSImage(systemSymbolName:"leaf.fill",accessibilityDescription:"Leaf Desk")
        updateMenu()
        do {
            service=try Server(wifi:{self.address},token:{self.secret},handle:handle)
            service?.failed={ [weak self] in self?.listening=false;self?.updateMenu() }
        } catch {listening=false;updateMenu()}
        board.onConnect = { [weak self] in self?.sync() }
        board.onChange = { [weak self] in self?.updateMenu() }
        sky.changed = { [weak self] in self?.syncClock() }
        NSWorkspace.shared.notificationCenter.addObserver(forName:NSWorkspace.didWakeNotification,
            object:nil,queue:.main){ [weak self] _ in self?.nextClock = .distantPast }
        maintenance=Timer.scheduledTimer(withTimeInterval:1,repeats:true){ [weak self] _ in self?.tick() }
        tick()
    }
    func applicationWillTerminate(_ notification:Notification){board.disconnect()}
    func applicationShouldHandleReopen(_ sender:NSApplication,hasVisibleWindows flag:Bool) -> Bool {
        openControls();return false
    }
    func tick(){
        board.maintain();sky.refresh();calendar.refresh()
        if Date()>=nextClock {
            nextClock=Date().addingTimeInterval(30)
            let current=wifiAddress()
            if current != address {
                address=current;updateMenu()
                if board.connected,let pairURL {board.send("url "+pairURL)}
            }
            syncClock()
        }
    }
    func syncClock(){
        guard board.connected else {return}
        let date=Date(), data=sky.state(date)
        let fields=[Int(date.timeIntervalSince1970)]+["sec","rise","set","weather","wind","east"].compactMap{data[$0]}
        board.send("clock "+fields.map(String.init).joined(separator:" "))
    }
    func sync() {
        syncClock()
        if let pairURL {board.send("url "+pairURL)}
        board.send("light \(light)")
        board.send("rotation \(rotation)")
        calendar.refresh(force:true)
    }
    func updateMenu(){
        let menu=NSMenu()
        func item(_ text:String,_ action:Selector?=nil) {
            let item=menu.addItem(withTitle:text,action:action,keyEquivalent:"")
            item.target=self
        }
        item(board.connected ? "Leaf is connected":"Waiting for USB")
        if !listening {item("Port 8787 is unavailable")}
        else if address==nil {item("Connect to Wi-Fi to pair")}
        menu.addItem(.separator())
        item("Open Leaf",#selector(openControls))
        item("Pair a phone…",#selector(showPairing))
        item("Forget paired phones…",#selector(revoke))
        menu.addItem(.separator())
        item("Quit Leaf Desk",#selector(quit))
        menuIcon.menu=menu
    }
    @objc func openControls(){NSWorkspace.shared.open(URL(string:"http://127.0.0.1:\(port)/")!)}
    @objc func showPairing(){
        NSWorkspace.shared.open(URL(string:"http://127.0.0.1:\(port)/#pair")!)
        if board.connected && address != nil {board.send("pair")}
    }
    @objc func revoke() {
        let alert=NSAlert()
        alert.messageText="Forget paired phones?"
        alert.informativeText="All devices will need to scan a new code."
        alert.addButton(withTitle:"Forget")
        alert.addButton(withTitle:"Cancel")
        guard alert.runModal() == .alertFirstButtonReturn else {return}
        secret=UUID().uuidString.replacingOccurrences(of:"-",with:"")
        prefs.set(secret,forKey:"key")
        if let pairURL {board.send("url "+pairURL)}
    }
    @objc func quit(){NSApp.terminate(nil)}

    func state(_ local:Bool) -> JSON {
        ["local":local,"board":board.status(),"sky":sky.state(Date()),"calendar":calendar.state(),"slots":calendar.ranges,
         "activities":calendar.activities,
         "brightness":light,"rotation":rotation]
    }

    func handle(_ path:String,_ body:JSON,_ local:Bool,_ respond:@escaping Respond) {
        if path=="/api/state" {respond(200,state(local));return}
        if path=="/api/calendars" {respond(200,calendar.state(details:true));return}
        if path=="/api/pairing" {
            guard local,let pairURL else {respond(403,[:]);return}
            respond(200,["qr":pairingImage(pairURL),"link":pairURL]);return
        }
        let finish:Completion={ok in respond(ok ? 200:409,self.state(local))}
        guard let action=body["action"] as? String else {respond(400,[:]);return}
        let value=body["value"] as? Int ?? -1
        switch action {
        case "weatherArea":
            guard local else { respond(403,[:]);return }
            guard let pair=body["area"] as? [Int],sky.configure(pair) else { respond(400,[:]);return }
            finish(true);return
        case "authorize": calendar.authorize();finish(true);return
        case "subscribe":
            guard let ids=body["ids"] as? [String] else {respond(400,[:]);return}
            finish(calendar.configure(ids,minutes:value,source:body["activityCalendar"] as? String));return
        default:break
        }
        guard board.connected else {respond(503,[:]);return}
        let command:String
        switch action {
        case "breaks" where (0...1202324).contains(value):command="breaks \(value)"
        case "water" where (0...1202324).contains(value):command="water \(value)"
        case "drink","remind","endBreak":command=action
        case "special" where [6,7,9].contains(value):command="special \(value)"
        case "start" where (1...86400).contains(value):command="start \(value)"
        case "page" where (0...2).contains(value):command="page \(value)"
        case "swipe" where [-1,1].contains(value):command=value<0 ? "prev":"next"
        case "point":
            guard let y=body["y"] as? Int,(0..<240).contains(value),(0..<240).contains(y) else {respond(400,[:]);return}
            command="point \(value) \(y)"
        case "half":command="half"
        case "tap":command="tap"
        case "try" where DayActivity(rawValue:value) != nil:command="try \(value)"
        case "act" where (0...4).contains(value):command="act \(value)"
        case "pause","stop","resume","close","dismiss":command=action
        case "pair" where local && address != nil:command="pair"
        case "light" where (5...100).contains(value):command="light \(value)"
        case "rotation" where (0...3).contains(value):command="rotation \(value)"
        case "test": command="test "+Sign.image(title:"Design review",date:Date().addingTimeInterval(300)).hex
        default:respond(400,[:]);return
        }
        board.send(command){ok in
            if ok && action=="light" {self.prefs.set(value,forKey:"brightness")}
            if ok && action=="rotation" {self.prefs.set(value,forKey:"rotation")}
            finish(ok)
        }
    }
}

let app=NSApplication.shared
let delegate=Companion()
app.setActivationPolicy(.accessory)
app.delegate=delegate
app.run()
