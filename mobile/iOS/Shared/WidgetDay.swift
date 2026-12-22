import Foundation

/// Only these integers cross into the widget extension. The pairing link,
/// calendar names and event titles never enter the shared container.
struct WidgetDay: Codable, Equatable {
    static let kind = "LeafGarden"
    static let group = "group.studio.leafdesk.pocket"
    static let key = "garden.v1"
    static var zone: Calendar {
        var cal = Calendar(identifier: .gregorian)
        cal.timeZone = .autoupdatingCurrent
        return cal
    }
    static let count = 4 * 6 * 7 * 11
    static let sample = ((1 * 6 + 3) * 7) * 11

    static func label(for frame:Int) -> String {
        let names = ["in the garden", "working on a laptop", "lifting weights", "reading",
                     "eating noodles", "having coffee", "out for a walk", "meditating",
                     "sleeping", "cooking", "painting"]
        let skies = ["a clear sky", "scattered clouds", "a cloudy sky", "mist", "rain", "snow", "a storm"]
        guard (0..<count).contains(frame) else { return "Leaf in the garden" }
        return "Leaf " + names[frame % names.count] + " with " + skies[frame / names.count % skies.count]
    }

    struct Activity: Codable, Equatable {
        let start, end, kind: Int
        init?(_ row: [Int]) {
            guard row.count == 3, row[0] >= 1_700_000_000, row[0] < row[1],
                  row[1] <= 4_294_967_295, (1...10).contains(row[2]) else { return nil }
            start = row[0]
            end = row[1]
            kind = row[2]
        }
    }
    var updated = 0
    var rise = 0
    var set = 0
    var weather = 0
    var tasks: [Activity] = []

    init() {}
    init?(state: [String: Any], now: Date = Date()) {
        guard let sky = state["sky"] as? [String: Any],
              let r = sky["rise"] as? Int, let s = sky["set"] as? Int,
              (1..<1440).contains(s), r > 0, r < s,
              let w = sky["weather"] as? Int, (0...6).contains(w) else { return nil }
        // Bucket the last contact. Routine 2-second polls should not cause
        // constant WidgetKit reloads.
        updated = Int(now.timeIntervalSince1970) / 1800 * 1800
        rise = r
        set = s
        weather = (sky["fresh"] as? Int) == 0 ? 0 : w
        let rows = state["activities"] as? [[Int]] ?? []
        tasks = rows.prefix(32).compactMap(Activity.init)
    }
    func activity(at epoch: Int) -> Int {
        let current = tasks.filter { $0.start <= epoch && epoch < $0.end }
        return current.min { a, b in
            if a.start != b.start { return a.start > b.start }
            if a.end != b.end { return a.end < b.end }
            return a.kind < b.kind
        }?.kind ?? 0
    }
    func frame(at date: Date) -> Int {
        let cal = Self.zone
        let stamp = Int(date.timeIntervalSince1970)
        let c = cal.dateComponents([.month, .hour, .minute], from: date)
        let minute = c.hour! * 60 + c.minute!
        let season = c.month! % 12 / 3
        let age = stamp - updated
        let recent = age >= 0 && age < 36 * 3600
        let w = recent && age < 3 * 3600 ? weather : 0
        let task = recent ? activity(at: stamp) : 0
        let sameDay = recent && cal.isDate(date, inSameDayAs: Date(timeIntervalSince1970: Double(updated)))
        let daylight = sameDay ? (rise, set) : (360,1080)
        let (r, s) = daylight
        let light: Int
        if minute < r - 40 || minute >= s + 40 { light = 0 }
        else if minute < r + 40 { light = 1 }
        else if minute < r + (s - r) / 3 { light = 2 }
        else if minute < s - (s - r) / 3 { light = 3 }
        else if minute < s - 40 { light = 4 }
        else { light = 5 }
        return ((season * 6 + light) * 7 + w) * 11 + task
    }
    // Build a sparse day, including actual task edges between solar changes.
    func changes(from date: Date) -> [(Date, Int)] {
        let start = Int(date.timeIntervalSince1970)
        let end = start + 24 * 3600
        var times = Set(stride(from: start / 300 * 300 + 300, through: end, by: 300))
        for task in tasks {
            for t in [task.start, task.end] where t > start && t <= end { times.insert(t) }
        }
        var result = [(date, frame(at: date))]
        for t in times.sorted() {
            let point = Date(timeIntervalSince1970: Double(t))
            let index = frame(at: point)
            if index != result.last!.1 { result.append((point, index)) }
        }
        return result
    }

    static func read() -> Self {
        guard let data = UserDefaults(suiteName: group)?.data(forKey: key),
              let day = try? JSONDecoder().decode(Self.self, from: data) else { return Self() }
        return day
    }
    @discardableResult
    static func store(_ day: Self?) -> Bool {
        guard let prefs = UserDefaults(suiteName: group) else { return false }
        if let day {
            if let prior = prefs.data(forKey: key),
               let saved = try? JSONDecoder().decode(Self.self, from: prior), saved == day { return false }
            guard let data = try? JSONEncoder().encode(day) else { return false }
            prefs.set(data, forKey: key)
        } else {
            guard prefs.object(forKey: key) != nil else { return false }
            prefs.removeObject(forKey: key)
        }
        return true
    }

    static func png(at index: Int, in url: URL) -> Data? {
        guard (0..<count).contains(index), let handle = try? FileHandle(forReadingFrom: url) else { return nil }
        defer { try? handle.close() }
        func pair(_ position: Int) -> (Int, Int)? {
            guard (try? handle.seek(toOffset: UInt64(position))) != nil,
                  let bytes = try? handle.read(upToCount: 8), bytes.count == 8 else { return nil }
            func word(_ offset: Int) -> Int {
                (0..<4).reduce(0) { $0 | (Int(bytes[offset + $1]) << (8 * $1)) }
            }
            return (word(0),word(4))
        }
        guard let (magic, n) = pair(0), magic == 0x4641454c, n == count,
              let (a, b) = pair(40 + index * 4), a >= 40 + (count + 1) * 4,
              b > a, b - a < 262144, (try? handle.seek(toOffset: UInt64(a))) != nil,
              let data = try? handle.read(upToCount: b-a), data.count == b-a else { return nil }
        return data
    }
}
