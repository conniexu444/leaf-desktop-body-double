import Foundation

var localCalendar: Calendar {
    var cal = Calendar(identifier:.gregorian)
    cal.timeZone = .autoupdatingCurrent
    return cal
}

func secondsHere(_ date: Date) -> Int {
    let c = localCalendar.dateComponents([.hour,.minute,.second],from:date)
    return (c.hour!*60+c.minute!)*60+c.second!
}
func formatted(_ date:Date, _ pattern:String) -> String {
    let fmt=DateFormatter()
    fmt.locale=Locale(identifier:"en_US_POSIX")
    fmt.timeZone=localCalendar.timeZone
    fmt.dateFormat=pattern
    return fmt.string(from:date)
}

struct Forecast: Codable {
    struct Now: Codable {
        let temperature_2m: Double
        let weather_code: Int
        let wind_speed_10m: Double
    }
    struct Days: Codable {
        let time, sunrise, sunset: [String]
    }
    let current: Now
    let daily: Days

    static func artwork(_ code:Int) -> Int {
        switch code {
        case 1,2: return 1
        case 3: return 2
        case 45,48: return 3
        case 71...77,85,86: return 5
        case 95...99: return 6
        case 51...67,80...82: return 4
        default: return 0
        }
    }

    func sun(_ date:Date) -> (Int,Int)? {
        func minutes(_ text:String) -> Int? {
            let hhmm=text.suffix(5).split(separator:":").compactMap{Int($0)}
            guard hhmm.count==2 else {return nil}
            return hhmm[0]*60+hhmm[1]
        }
        guard let i=daily.time.firstIndex(of:formatted(date,"yyyy-MM-dd")),
              i<daily.sunrise.count, i<daily.sunset.count,
              let rise=minutes(daily.sunrise[i]),let set=minutes(daily.sunset[i]),
              rise>=0,rise<set,set<1440 else {return nil}
        return (rise,set)
    }
}

// Town coordinates are optional, rounded to tenths and kept outside the shared kit.
struct WeatherArea: Codable, Equatable {
    let latitude, longitude: Int
    init?(_ pair: [Int]) {
        guard pair.count == 2, (-900...900).contains(pair[0]), (-1800...1800).contains(pair[1]) else { return nil }
        latitude = pair[0]
        longitude = pair[1]
    }
    var url: URL? {
        var url = URLComponents(string:"https://api.open-meteo.com/v1/forecast")
        url?.queryItems = [
            URLQueryItem(name:"latitude",value:String(Double(latitude)/10)),
            URLQueryItem(name:"longitude",value:String(Double(longitude)/10)),
            URLQueryItem(name:"current",value:"temperature_2m,weather_code,wind_speed_10m"),
            URLQueryItem(name:"daily",value:"sunrise,sunset"),
            URLQueryItem(name:"timezone",value:"auto"),
            URLQueryItem(name:"temperature_unit",value:"fahrenheit"),
            URLQueryItem(name:"wind_speed_unit",value:"mph"),
            URLQueryItem(name:"forecast_days",value:"2")
        ]
        return url?.url
    }
}

final class Sky {
    private let prefs: UserDefaults
    private var area: WeatherArea?
    private var cached: Forecast?
    private var received = Date.distantPast
    private var next = Date.distantPast
    private let session = URLSession(configuration:.ephemeral)
    private var task: URLSessionDataTask?
    private var revision = 0
    var changed: ()->Void = {}

    init(prefs: UserDefaults = .standard) {
        self.prefs = prefs
        if let pair = prefs.array(forKey:"weatherArea") as? [Int], let saved = WeatherArea(pair) {
            area = saved
            if let bytes = prefs.data(forKey:"areaForecast") {
                cached = try? JSONDecoder().decode(Forecast.self,from:bytes)
                received = prefs.object(forKey:"areaTime") as? Date ?? .distantPast
            }
        }
    }

    func configure(_ pair: [Int]) -> Bool {
        let choice = WeatherArea(pair)
        guard pair.isEmpty || choice != nil else { return false }
        revision += 1
        task?.cancel()
        task = nil
        cached = nil
        area = choice
        received = .distantPast
        next = .distantPast
        for key in ["weatherArea","areaForecast","areaTime"] { prefs.removeObject(forKey:key) }
        if choice != nil { prefs.set(pair,forKey:"weatherArea") }
        changed()
        return true
    }

    func refresh() {
        guard task == nil, Date() >= next, let url = area?.url else { return }
        let version = revision
        let request = URLRequest(url:url,cachePolicy:.reloadIgnoringLocalCacheData,timeoutInterval:20)
        task = session.dataTask(with:request) { data,response,_ in
            DispatchQueue.main.async {
                guard self.revision == version else { return }
                self.task = nil
                guard (response as? HTTPURLResponse)?.statusCode == 200, let data,
                      let forecast = try? JSONDecoder().decode(Forecast.self,from:data) else {
                    self.next = Date().addingTimeInterval(120)
                    return
                }
                self.received = Date()
                self.cached = forecast
                self.prefs.set(try? JSONEncoder().encode(forecast),forKey:"areaForecast")
                self.prefs.set(self.received,forKey:"areaTime")
                self.next = Date().addingTimeInterval(900)
                self.changed()
            }
        }
        task?.resume()
    }

    func state(_ date: Date) -> [String:Int] {
        let solar = cached?.sun(date)
        let current = received.timeIntervalSince(date) > -10800 ? cached?.current : nil
        let zone = localCalendar.timeZone.secondsFromGMT(for:date)
        return ["epoch":Int(date.timeIntervalSince1970),"sec":secondsHere(date),
                "east":zone > 0 ? 1:0, "configured":area == nil ? 0:1,
                "rise":solar?.0 ?? 360,"set":solar?.1 ?? 1080,"estimated":solar == nil ? 1:0,
                "weather":Forecast.artwork(current?.weather_code ?? 0),
                "wind":min(300,max(0,Int((current?.wind_speed_10m ?? 0).rounded()))),
                "temp":Int((current?.temperature_2m ?? -999).rounded()),
                "fresh":current != nil && received.timeIntervalSince(date) > -1800 ? 1:0]
    }
}
