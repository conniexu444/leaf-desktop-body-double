import Foundation
import Security

typealias Object = [String: Any]

struct Endpoint {
    let root: URL
    private let key: String

    init?(_ raw: String) {
        let link = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        guard link.count <= 100, let parts = URLComponents(string: link),
              let host = parts.host, let token = parts.fragment,
              token.range(of: "^[0-9a-fA-F]{32}$", options: .regularExpression) != nil,
              let endpoint = URL(string:"http://\(host)\(parts.port == nil ? "" : ":8787")/"),
              link == endpoint.absoluteString + "#" + token else { return nil }
        let fields = host.components(separatedBy: ".")
        let bytes = fields.compactMap(UInt8.init)
        guard bytes.count == 4, fields == bytes.map(String.init) else { return nil }
        let lan = bytes[0] == 10 || (bytes[0] == 192 && bytes[1] == 168)
            || (bytes[0] == 172 && (16...31).contains(bytes[1]))
        guard lan, parts.port == 8787 || (host == "192.168.4.1" && parts.port == nil) else {return nil}
        key = token
        root = endpoint
    }
    func request(_ path: String, body: Object?) throws -> URLRequest {
        guard (body == nil && ["state","calendars"].contains(path)) ||
                (body != nil && path == "action") else {throw URLError(.badURL)}
        var request = URLRequest(url:root.appendingPathComponent("api/" + path))
        request.timeoutInterval = 7
        request.setValue("Bearer " + key, forHTTPHeaderField:"Authorization")
        if let body {
            request.httpMethod = "POST"
            request.setValue("application/json",forHTTPHeaderField:"Content-Type")
            request.httpBody = try JSONSerialization.data(withJSONObject:body)
        }
        return request
    }
}

enum PrivateLink {
    static let query: Object = [
        kSecClass as String:kSecClassGenericPassword,
        kSecAttrService as String:"studio.leafdesk.pocket",
        kSecAttrAccount as String:"paired-leaf"
    ]
    static func read() -> Endpoint? {
        var params=query
        params[kSecReturnData as String]=true
        var result:CFTypeRef?
        guard SecItemCopyMatching(params as CFDictionary,&result) == errSecSuccess,
              let bytes=result as? Data else {return nil}
        return Endpoint(String(decoding:bytes,as:UTF8.self))
    }
    static func store(_ raw:String) -> Bool {
        let value:Object=[
            kSecValueData as String:Data(raw.utf8),
            kSecAttrAccessible as String:kSecAttrAccessibleWhenUnlockedThisDeviceOnly
        ]
        let status=SecItemUpdate(query as CFDictionary,value as CFDictionary)
        if status==errSecItemNotFound {
            return SecItemAdd(query.merging(value){_,v in v} as CFDictionary,nil)==errSecSuccess
        }
        return status==errSecSuccess
    }
    static func remove() {
        SecItemDelete(query as CFDictionary)
    }
}

final class LocalTransport:NSObject,URLSessionTaskDelegate {
    private lazy var session:URLSession = {
        let config=URLSessionConfiguration.ephemeral
        config.httpShouldSetCookies=false
        config.urlCache=nil
        config.timeoutIntervalForResource=10
        return URLSession(configuration:config,delegate:self,delegateQueue:nil)
    }()

    func urlSession(_ session:URLSession, task:URLSessionTask,
                    willPerformHTTPRedirection response:HTTPURLResponse, newRequest request:URLRequest,
                    completionHandler:@escaping (URLRequest?) -> Void) {
        completionHandler(nil)
    }

    func fetch(_ endpoint:Endpoint, _ path:String, body:Object?=nil) async -> Object {
        do {
            let request=try endpoint.request(path,body:body)
            let (bytes,response)=try await session.data(for:request)
            guard let http=response as? HTTPURLResponse,bytes.count<=131072 else {return ["status":503]}
            let result=(try? JSONSerialization.jsonObject(with:bytes)) as? Object ?? [:]
            return ["status":http.statusCode,"result":result]
        } catch {return ["status":503]}
    }
}
