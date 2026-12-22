import AppKit
import EventKit
import CryptoKit

struct Reminder: Equatable {
    let start,finish: Int
    let kind: DayActivity
    let alerts: Bool
    let from,to:Int
    let key: UInt32
    let title: String

    init(id:String,title:String,start:Date,end:Date?=nil,day:Date?=nil,kind:DayActivity = .free,alerts:Bool=true) {
        let today=localCalendar.startOfDay(for:day ?? start)
        let finish=end ?? start.addingTimeInterval(3600)
        let a=start<today ? 0:secondsHere(start)/60
        let b=localCalendar.isDate(finish,inSameDayAs:today) ? (secondsHere(finish)+59)/60:1440
        from=a
        to=min(1440,max(a+1,b))
        self.start=Int(start.timeIntervalSince1970)
        self.finish=max(self.start+1,Int(finish.timeIntervalSince1970))
        self.kind=kind
        self.alerts=alerts
        self.title=title
        let bytes=SHA256.hash(data:Data("\(id):\(self.start)".utf8))
        key=max(1,bytes.prefix(4).reduce(UInt32(0)){ ($0<<8)|UInt32($1) })
    }

    func command(lead:Int) -> String {
        let date=Date(timeIntervalSince1970:Double(start))
        return "event \(start-lead*60) \(start) \(key) \(from) \(to) \(finish) \(kind.rawValue) \(alerts ? 1 : 0) \(Sign.label(title:title,minutes:to-from).hex) \(Sign.image(title:title,date:date).hex)"
    }
}

final class CalendarLink {
    private lazy var store=EKEventStore()
    private let prefs=UserDefaults.standard
    private let board:Board
    private var pending=false
    private var again=false
    private var last:[Reminder]?
    private var lastLead:Int?
    private(set) var ranges:[[Int]]=[]
    private(set) var activities:[[Int]]=[]
    private var next=Date.distantPast
    private var options: [EKCalendar]=[]
    private var requested=false
    private var selection: [String] {
        get { prefs.stringArray(forKey:"selectedCalendars") ?? [] }
        set { prefs.set(newValue,forKey:"selectedCalendars") }
    }
    // Task matching is opt-in and independent of the calendar checkboxes.
    private var activityCalendar: String {
        get {prefs.string(forKey:"activityCalendar") ?? "off"}
        set {prefs.set(newValue,forKey:"activityCalendar")}
    }
    private var activityIDs: Set<String> {
        switch activityCalendar {
        case "off": return []
        case "selected": return Set(selection)
        default: return [activityCalendar]
        }
    }
    private var lead: Int {
        get { let value=prefs.integer(forKey:"lead");return value==0 ? 5:value }
        set {prefs.set(newValue,forKey:"lead")}
    }
    private var granted:Bool { EKEventStore.authorizationStatus(for:.event) == .fullAccess }

    init(board:Board) {
        self.board=board
        NotificationCenter.default.addObserver(forName:.EKEventStoreChanged,object:nil,queue:.main){[weak self] _ in
            self?.next=Date().addingTimeInterval(1)
        }
    }

    func state(details:Bool=false) -> JSON {
        let access=EKEventStore.authorizationStatus(for:.event)
        var data:JSON=["permission":granted ? "allowed":access == .notDetermined ? "ask":"denied",
                       "requesting":requested,"enabled":granted && !selection.isEmpty,
                       "following":granted && !activityIDs.isEmpty,
                       "lead":lead,"count":selection.count,"syncing":pending]
        if details && granted {
            loadChoices()
            data["activityCalendar"]=activityCalendar
            data["choices"]=options.map{ ["name":$0.title,"id":$0.calendarIdentifier,
                "chosen":selection.contains($0.calendarIdentifier)] as JSON }
        }
        return data
    }
    private func loadChoices() {
        options=store.calendars(for:.event).sorted{$0.title.localizedStandardCompare($1.title) == .orderedAscending}
    }
    func authorize() {
        guard !requested,!granted,EKEventStore.authorizationStatus(for:.event) == .notDetermined else {return}
        requested=true
        NSApp.activate(ignoringOtherApps:true)
        store.requestFullAccessToEvents { [weak self] _,_ in
            DispatchQueue.main.async {
                self?.requested=false
                self?.refresh(force:true)
            }
        }
    }
    func configure(_ ids:[String],minutes:Int,source:String?=nil) -> Bool {
        guard [1,5,10,15,30].contains(minutes) else {return false}
        let choice=source ?? activityCalendar
        var chosen=Set(ids)
        if choice != "off" && choice != "selected" {chosen.insert(choice)}
        if !chosen.isEmpty {
            guard granted else {return false}
            loadChoices()
            guard chosen.isSubset(of:Set(options.map{$0.calendarIdentifier})) else {return false}
        }
        activityCalendar=choice
        selection=Array(Set(ids))
        lead=minutes
        refresh(force:true)
        return true
    }

    private func meetings(_ date:Date) -> [Reminder] {
        let alerts=Set(selection),tasks=activityIDs
        let included=alerts.union(tasks)
        guard granted,!included.isEmpty else {return []}
        loadChoices()
        let calendars=options.filter{included.contains($0.calendarIdentifier)}
        guard !calendars.isEmpty else {return []}
        let end=localCalendar.date(byAdding:.day,value:1,to:localCalendar.startOfDay(for:date))!
        let predicate=store.predicateForEvents(withStart:localCalendar.startOfDay(for:date),end:end,calendars:calendars)
        let events=store.events(matching:predicate).filter{ e in
            !e.isAllDay && e.endDate>localCalendar.startOfDay(for:date) && e.startDate<end && e.status != .canceled &&
            !(e.attendees ?? []).contains{$0.isCurrentUser && $0.participantStatus == .declined}
        }.sorted{$0.startDate<$1.startDate}
        let upcoming=events.filter{$0.endDate>date}.prefix(32)
        let earlier=events.filter{$0.endDate<=date}.suffix(32-upcoming.count)
        return (earlier+upcoming).sorted{$0.startDate<$1.startDate}.map{e in
            let id=e.calendar.calendarIdentifier
            let kind=tasks.contains(id) ? DayActivity.match(e.title ?? "") : .free
            return Reminder(id:e.calendarItemIdentifier,title:e.title ?? "Event",start:e.startDate,
                            end:e.endDate,day:date,kind:kind,alerts:alerts.contains(id))
        }
    }

    func refresh(force:Bool=false) {
        if force {last=nil;next = .distantPast}
        guard board.connected,Date()>=next else {return}
        if pending {again=true;return}
        next=Date().addingTimeInterval(60)
        let list=meetings(Date())
        let minutes=lead
        if list==last && lastLead==minutes {return}
        pending=true
        board.send("begin") { [weak self] ok in
            self?.upload(list,minutes,0,ok)
        }
    }

    private func upload(_ list:[Reminder],_ minutes:Int,_ index:Int,_ ok:Bool) {
        if ok && index<list.count {
            board.send(list[index].command(lead:minutes)) { [weak self] success in
                self?.upload(list,minutes,index+1,success)
            }
            return
        }
        let finish:Completion={ [weak self] accepted in
            guard let self else {return}
            self.pending=false
            if accepted {
                self.last=list
                self.lastLead=minutes
                self.ranges=list.map{[$0.from,$0.to]}
                self.activities=list.filter{$0.kind != .free}.map{[$0.start,$0.finish,$0.kind.rawValue]}
            }
            else { self.last=nil;self.next=Date().addingTimeInterval(10) }
            if self.again {self.again=false;self.refresh(force:true)}
        }
        if ok {board.send("commit \(list.count)",reply:finish)}
        else {finish(false)}
    }
}
