import SwiftUI
import WidgetKit

struct LeafEntry: TimelineEntry {
    let date: Date
    let frame: Int
}

struct LeafTimeline: TimelineProvider {
    typealias Entry = LeafEntry

    func placeholder(in context: Context) -> LeafEntry {
        LeafEntry(date: Date(), frame: WidgetDay.sample)
    }
    func getSnapshot(in context: Context, completion: @escaping (LeafEntry) -> Void) {
        let now = Date()
        let index = context.isPreview ? WidgetDay.sample : WidgetDay.read().frame(at: now)
        completion(LeafEntry(date: now, frame: index))
    }
    func getTimeline(in context: Context, completion: @escaping (Timeline<LeafEntry>) -> Void) {
        let now = Date()
        let entries = WidgetDay.read().changes(from: now).map { LeafEntry(date: $0.0, frame: $0.1) }
        completion(Timeline(entries: entries, policy: .after(now.addingTimeInterval(6 * 3600))))
    }
}

struct LeafTile: View {
    let entry: LeafEntry

    private var sprite: Image {
        guard let url = Bundle.main.url(forResource: "Garden", withExtension: "dat"),
              let bytes = WidgetDay.png(at: entry.frame, in: url),
              let bitmap = UIImage(data: bytes) else { return Image("GardenPreview") }
        return Image(uiImage: bitmap)
    }
    var body: some View {
        let art = sprite.resizable().interpolation(.none)
        Group {
            if #available(iOS 18.0, *) {
                art.widgetAccentedRenderingMode(.fullColor)
            } else { art }
        }
        .scaledToFill()
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .clipped()
        .accessibilityElement(children: .ignore)
        .accessibilityLabel(Text(WidgetDay.label(for: entry.frame)))
        .containerBackground(for: .widget) { Color(red: 0.6, green: 0.83, blue: 1.0) }
    }
}

@main
struct LeafWidget: Widget {
    var body: some WidgetConfiguration {
        StaticConfiguration(kind: WidgetDay.kind, provider: LeafTimeline()) { entry in
            LeafTile(entry: entry)
        }
        .configurationDisplayName("Leaf")
        .description("A little garden that follows your day.")
        .supportedFamilies([.systemSmall])
        .contentMarginsDisabled()
    }
}
