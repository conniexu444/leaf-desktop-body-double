import Foundation

/// Numeric values are shared with Scene.h and the offline phone artwork.
/// Only a chosen task calendar is classified. This never sends titles out for analysis.
enum DayActivity: Int, CaseIterable {
    case free, work, gym, read, meal, coffee, walk, yoga, sleep, cook, art

    // More specific activities win over general words like "work" and "break".
    private static let rules: [(DayActivity, Set<String>, [String])] = [
        (.gym, ["gym","workout","weightlifting","lifting","weights","barbell","barbells","strength","squats","crossfit","fitness","deadlifts","training"], ["🏋","💪"]),
        (.yoga, ["yoga","meditate","meditation","stretch","stretching","mindfulness","breathe","pilates"], ["🧘"]),
        (.walk, ["walk","walking","run","running","jog","jogging","hike","hiking","stroll","steps","treadmill"], ["🏃","🚶","🥾"]),
        (.sleep, ["nap","sleep","bedtime","snooze","napping","sleeping"], ["💤","😴"]),
        (.cook, ["cook","cooking","bake","baking","kitchen"], ["🍳","🧑‍🍳"]),
        (.meal, ["meal","eat","eating","breakfast","lunch","dinner","brunch","supper","snack","ramen","noodles"], ["🍜","🍽","🍱","🥗"]),
        (.coffee, ["coffee","cafe","tea","matcha","espresso","latte","cappuccino"], ["☕","🍵"]),
        (.art, ["art","paint","painting","draw","drawing","sketch","sketching","illustrate","illustration"], ["🎨","🖌"]),
        (.read, ["read","reading","book","books","study","studying","class","learn","learning","homework","library","lecture","course","revision"], ["📚","📖"]),
        (.work, ["work","working","wfh","desk","office","computer","laptop","code","coding","programming","write","writing","focus","emails","email","inbox","meeting","meetings","sync","standup","zoom","design","admin","call","calls","project","research","review","planning","schoolwork"], ["💻","🧑‍💻","⌨"])
    ]

    static func match(_ title:String) -> Self {
        let text=title.folding(options:[.caseInsensitive,.diacriticInsensitive],locale:Locale(identifier:"en_US_POSIX"))
        let words=Set(text.split{ !$0.isLetter && !$0.isNumber }.map(String.init))
        // A tag can override the rest of a title, e.g. “Gym app design #work”.
        for token in text.split(omittingEmptySubsequences:false,whereSeparator: { $0=="#" || $0=="[" }).dropFirst() {
            let tag=String(token.prefix(while: { $0.isLetter }))
            if tag=="free" || tag=="idle" {return .free}
            if let rule=rules.first(where: {$0.1.contains(tag)}) {return rule.0}
        }
        if text.range(of:#"\b(work[ -]out|leg day|push day|pull day)\b"#,options:.regularExpression) != nil {return .gym}
        if text.range(of:#"\bmeal prep\b"#,options:.regularExpression) != nil {return .cook}
        for (kind,_,symbols) in rules where symbols.contains(where: { text.range(of:$0,options:.literal) != nil }) {return kind}
        for (kind,keywords,_) in rules where !words.isDisjoint(with:keywords) {return kind}
        return .free
    }
}
