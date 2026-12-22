import SwiftUI
import WidgetKit
import WebKit
import AVFoundation

@main
struct LeafApp: App {
    @State private var link=LeafLink()

    var body: some Scene {
        WindowGroup {
            Controller(link:link)
                .ignoresSafeArea(.container)
                .fullScreenCover(isPresented:$link.scanning) {
                    Scanner { code in
                        link.finishScan(code)
                    }
                    .ignoresSafeArea()
                    .interactiveDismissDisabled()
                }
        }
    }
}

@MainActor @Observable
final class LeafLink:NSObject, WKScriptMessageHandler, WKNavigationDelegate {
    var scanning=false
    @ObservationIgnored weak var web:WKWebView?
    @ObservationIgnored private var scanID:Int?
    @ObservationIgnored private let network=LocalTransport()
    @ObservationIgnored private var endpoint=PrivateLink.read()

    func webView(_ webView:WKWebView,decidePolicyFor action:WKNavigationAction,
                 decisionHandler:@escaping (WKNavigationActionPolicy)->Void){
        guard let url=action.request.url else {decisionHandler(.cancel);return}
        let page=Bundle.main.url(forResource:"Leaf",withExtension:"html")
        decisionHandler(url == page ? .allow : .cancel)
    }

    func userContentController(_ controller:WKUserContentController,didReceive message:WKScriptMessage) {
        guard message.frameInfo.isMainFrame, let json=message.body as? String,json.utf8.count<16384,
              let data=try? JSONSerialization.jsonObject(with:Data(json.utf8)) as? Object,
              let id=data["id"] as? Int,let method=data["method"] as? String else {return}
        Task { await handle(id,method,data) }
    }
    private func handle(_ id:Int,_ method:String,_ data:Object) async {
        switch method {
        case "saved":
            #if LEAF_PAIR_TEST && targetEnvironment(simulator)
            let fixture=URL(fileURLWithPath:NSTemporaryDirectory()).appendingPathComponent("test-link")
            if let value=try? String(contentsOf:fixture,encoding:.utf8) {
                try? FileManager.default.removeItem(at:fixture)
                _=await pair(value)
            }
            #endif
            if endpoint==nil { updateWidget(nil) }
            reply(id,["paired":endpoint != nil])
        case "forget":
            pairGeneration += 1
            endpoint=nil
            PrivateLink.remove()
            updateWidget(nil)
            reply(id,[:])
        case "api":
            guard let path=data["path"] as? String,let endpoint else {reply(id,["status":401]);return}
            let replyLink=endpoint.root
            let generation=pairGeneration
            let response=await network.fetch(endpoint,path,body:data["body"] as? Object)
            if generation==pairGeneration, self.endpoint?.root==replyLink,
               response["status"] as? Int==200, let state=response["result"] as? Object,
               let day=WidgetDay(state:state) { updateWidget(day) }
            reply(id,response)
        case "link":
            reply(id,await pair(data["url"] as? String ?? ""))
        case "scan":
            guard scanID==nil else {reply(id,["cancelled":true]);return}
            guard AVCaptureDevice.default(for:.video) != nil,
                  await AVCaptureDevice.requestAccess(for:.video) else {reply(id,["permission":true]);return}
            scanID=id
            scanning=true
        default:reply(id,["status":400])
        }
    }
    @ObservationIgnored private var pairGeneration=0
    private func updateWidget(_ day: WidgetDay?) {
        if WidgetDay.store(day) { WidgetCenter.shared.reloadTimelines(ofKind:WidgetDay.kind) }
    }
    private func pair(_ raw:String) async -> Object {
        let link=raw.trimmingCharacters(in:.whitespacesAndNewlines)
        guard let candidate=Endpoint(link) else {return ["invalid":true]}
        let response=await network.fetch(candidate,"state")
        guard response["status"] as? Int==200,let state=response["result"] as? Object,
              state["board"] is Object,state["sky"] is Object,state["calendar"] is Object,
              PrivateLink.store(link) else {return ["paired":false]}
        pairGeneration += 1
        endpoint=candidate
        updateWidget(WidgetDay(state:state))
        return ["paired":true,"state":state]
    }
    func finishScan(_ value:String?) {
        guard let id=scanID else {return}
        scanID=nil
        scanning=false
        guard let value else {reply(id,["cancelled":true]);return}
        Task {reply(id,await pair(value))}
    }
    private func reply(_ id:Int,_ response:Object){
        guard let bytes=try? JSONSerialization.data(withJSONObject:response) else {return}
        let script="window.leafResult(\(id),'\(bytes.base64EncodedString())')"
        web?.evaluateJavaScript(script)
    }
}

struct Controller:UIViewRepresentable {
    let link:LeafLink
    func makeUIView(context:Context)->WKWebView {
        let config=WKWebViewConfiguration()
        config.websiteDataStore = .nonPersistent()
        config.userContentController.add(link,name:"leaf")
        let view=WKWebView(frame:.zero,configuration:config)
        view.navigationDelegate=link
        link.web=view
        view.scrollView.contentInsetAdjustmentBehavior = .never
        view.isOpaque=false
        view.backgroundColor=UIColor(red:0.965,green:0.969,blue:0.922,alpha:1)
        if let page=Bundle.main.url(forResource:"Leaf",withExtension:"html") {
            view.loadFileURL(page,allowingReadAccessTo:page)
        }
        return view
    }
    func updateUIView(_ view:WKWebView,context:Context){}
}
