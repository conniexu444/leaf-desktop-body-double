import Foundation
import Network

let port: UInt16=8787

func wifiAddress() -> String? {
    var list:UnsafeMutablePointer<ifaddrs>?
    guard getifaddrs(&list)==0,let first=list else {return nil}
    defer {freeifaddrs(first)}
    for ptr in sequence(first:first,next:{$0.pointee.ifa_next}) {
        let entry=ptr.pointee
        guard let address=entry.ifa_addr,address.pointee.sa_family==AF_INET,
              String(cString:entry.ifa_name)=="en0" else {continue}
        var host=[CChar](repeating:0,count:Int(NI_MAXHOST))
        if getnameinfo(address,socklen_t(address.pointee.sa_len),&host,socklen_t(host.count),nil,0,NI_NUMERICHOST)==0 {
            return String(cString:host)
        }
    }
    return nil
}

private let files = ["/":("index.html","text/html; charset=utf-8"),"/leaf.css":("leaf.css","text/css"),
                     "/leaf.js":("leaf.js","text/javascript"),"/leaf.wasm":("leaf.wasm","application/wasm"),
                     "/icons.js":("icons.js","text/javascript"),"/icon.png":("icon.png","image/png")]
typealias Respond = (Int,JSON)->Void

/// A single bounded request per connection. No cookies, CORS, or URL secrets.
final class Server {
    private let listener:NWListener
    private let wifi:()->String?
    private let token:()->String
    private let handle:(String,JSON,Bool,@escaping Respond)->Void
    private var clients=0
    var failed: ()->Void = {}

    init(wifi:@escaping ()->String?,token:@escaping ()->String,
         handle:@escaping (String,JSON,Bool,@escaping Respond)->Void) throws {
        self.wifi=wifi;self.token=token;self.handle=handle
        let tcp=NWParameters.tcp
        tcp.allowLocalEndpointReuse=true
        listener=try NWListener(using:tcp,on:NWEndpoint.Port(rawValue:port)!)
        listener.stateUpdateHandler={ [weak self] state in
            if case .failed = state {self?.failed()}
        }
        listener.newConnectionHandler={ [weak self] client in self?.accept(client) }
        listener.start(queue:.main)
    }

    private func accept(_ client:NWConnection) {
        guard clients<32,case let .hostPort(host,_) = client.endpoint else {client.cancel();return}
        let local:Bool
        switch host {
        case let .ipv4(ip): local=ip.isLoopback
        case let .ipv6(ip): local=ip.isLoopback || ip.asIPv4?.isLoopback==true
        default: local=false
        }
        clients+=1
        client.stateUpdateHandler = { [weak self] state in
            switch state {
            case .cancelled:self?.clients-=1
            case .failed:client.cancel()
            default:break
            }
        }
        client.start(queue:.main)
        DispatchQueue.main.asyncAfter(deadline:.now()+10) { [weak client] in client?.cancel() }
        read(client,Data(),local)
    }
    private func read(_ client:NWConnection,_ previous:Data,_ local:Bool) {
        client.receive(minimumIncompleteLength:1,maximumLength:16384){[weak self] bytes,_,ended,error in
            guard let self,let bytes,error==nil else {client.cancel();return}
            let data=previous+bytes
            guard data.count<=16384 else {client.cancel();return}
            func more(){
                if ended {client.cancel()}else{self.read(client,data,local)}
            }
            guard let marker=data.range(of:Data("\r\n\r\n".utf8)) else {more();return}
            let lines=String(decoding:data[..<marker.lowerBound],as:UTF8.self).components(separatedBy:"\r\n")
            let first=lines[0].components(separatedBy:" ")
            var headers=[String:String]()
            for line in lines.dropFirst() {
                let pieces=line.split(separator:":",maxSplits:1)
                if pieces.count==2 {headers[pieces[0].lowercased()]=pieces[1].trimmingCharacters(in:.whitespaces)}
            }
            guard first.count==3,let size=Int(headers["content-length"] ?? "0"),size>=0,size<=8192,
                  headers["transfer-encoding"]==nil else {client.cancel();return}
            guard data.count-marker.upperBound>=size else {more();return}
            self.route(client,local,first[0],first[1],headers,Data(data[marker.upperBound...].prefix(size)))
        }
    }
    private func route(_ client:NWConnection,_ local:Bool,_ method:String,_ path:String,
                       _ headers:[String:String],_ body:Data) {
        let respond:Respond={code,object in
            let data=(try? JSONSerialization.data(withJSONObject:object)) ?? Data("{}".utf8)
            self.send(client,code,"application/json",data)
        }
        let host=headers["host"] ?? ""
        let loopback=local && ["127.0.0.1:\(port)","localhost:\(port)","[::1]:\(port)"].contains(host)
        guard loopback || (wifi() != nil && host=="\(wifi() ?? ""):\(port)") else {respond(403,[:]);return}
        if method=="GET",let (file,mime)=files[path],
           let url=Bundle.main.resourceURL?.appendingPathComponent("web/"+file),
           let data=try? Data(contentsOf:url) {
            send(client,200,mime,data);return
        }
        if method=="GET" && path=="/local" && loopback {
            respond(200,["token":token()]);return
        }
        guard path.hasPrefix("/api/") else {respond(404,[:]);return}
        guard headers["authorization"]=="Bearer "+token(),
              headers["origin"].map({$0=="http://"+host}) ?? true else {respond(401,[:]);return}
        if method=="GET" && ["/api/state","/api/calendars","/api/pairing"].contains(path) {
            handle(path,[:],loopback,respond)
        } else if method=="POST",path=="/api/action",headers["content-type"]=="application/json",
                  let data=(try? JSONSerialization.jsonObject(with:body)) as? JSON {
            handle(path,data,loopback,respond)
        } else {respond(400,[:])}
    }
    private func send(_ client:NWConnection,_ status:Int,_ type:String,_ body:Data) {
        let lines=[
            "HTTP/1.1 \(status) \(status==200 ? "OK":"Error")",
            "Content-Length: \(body.count)","Content-Type: \(type)","Connection: close",
            "Cache-Control: no-store","Referrer-Policy: no-referrer","X-Content-Type-Options: nosniff",
            "Content-Security-Policy: default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; img-src 'self' data:; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'","",""]
        let data=Data(lines.joined(separator:"\r\n").utf8)+body
        client.send(content:data,completion:.contentProcessed{_ in client.cancel()})
    }
}
