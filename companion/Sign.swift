import AppKit
import CoreText

enum Sign {
    private static let gaegu: NSFont? = {
        if let url=Bundle.main.url(forResource:"Gaegu-Bold",withExtension:"ttf",subdirectory:"Fonts") {
            CTFontManagerRegisterFontsForURL(url as CFURL,.process,nil)
        }
        return NSFont(name:"Gaegu-Bold",size:18)
    }()

    private static func calendarFont(_ size:CGFloat) -> NSFont {
        gaegu?.withSize(size) ?? .systemFont(ofSize:size*0.8,weight:.bold)
    }

    // A second, shorter line of type goes inside the analog schedule.
    static func label(title:String,minutes:Int) -> Data {
        let width=80,height=16
        let ctx=CGContext(data:nil,width:width,height:height,bitsPerComponent:8,bytesPerRow:width,
                          space:CGColorSpaceCreateDeviceGray(),bitmapInfo:CGImageAlphaInfo.none.rawValue)!
        ctx.setFillColor(gray:1,alpha:1)
        ctx.fill(CGRect(x:0,y:0,width:width,height:height))
        ctx.setAllowsFontSmoothing(false)
        let title=title.split(whereSeparator:{$0.isWhitespace}).joined(separator:" ")
        func line(_ s:String,_ size:CGFloat) -> CTLine {
            CTLineCreateWithAttributedString(NSAttributedString(string:s,attributes:[
                .font:calendarFont(size),.foregroundColor:NSColor.black]))
        }
        // The label now runs out along the radius. Leave room at the
        // narrow end of short events and try smaller type before truncating.
        let text=title.isEmpty ? "Meeting" : String(title.prefix(100))
        let limit=Double(min(72,max(22,minutes+16)))
        var size:CGFloat=minutes<40 ? 16:18
        var original=line(text,size)
        while size>14 && CTLineGetTypographicBounds(original,nil,nil,nil)>limit {
            size-=1
            original=line(text,size)
        }
        let cropped=CTLineCreateTruncatedLine(original,limit,.end,line("…",size)) ?? original
        let bounds=CTLineGetBoundsWithOptions(cropped,.useGlyphPathBounds)
        let scale=min(1,CGFloat(height)/max(1,bounds.height))
        ctx.translateBy(x:CGFloat(width)/2,y:CGFloat(height)/2)
        ctx.scaleBy(x:scale,y:scale)
        ctx.textPosition=CGPoint(x:-bounds.midX,y:-bounds.midY)
        CTLineDraw(cropped,ctx)
        let bytes=ctx.data!.assumingMemoryBound(to:UInt8.self)
        var bits=Data(count:160)
        for i in 0..<(width*height) where bytes[i]<153 {bits[i/8] |= UInt8(128>>(i%8))}
        return bits
    }

    static func image(title:String, date:Date) -> Data {
        let width=160,height=52
        let ctx=CGContext(data:nil,width:width,height:height,bitsPerComponent:8,bytesPerRow:width,
                          space:CGColorSpaceCreateDeviceGray(),bitmapInfo:CGImageAlphaInfo.none.rawValue)!
        ctx.setFillColor(gray:1,alpha:1)
        ctx.fill(CGRect(x:0,y:0,width:width,height:height))
        ctx.setFillColor(gray:0,alpha:1)
        ctx.setAllowsFontSmoothing(false)
        func line(_ text:String,_ size:CGFloat) -> CTLine {
            CTLineCreateWithAttributedString(NSAttributedString(string:text,attributes:[
                .font:calendarFont(size),.foregroundColor:NSColor.black]))
        }
        func length(_ line:CTLine) -> Double {CTLineGetTypographicBounds(line,nil,nil,nil)}
        func draw(_ line:CTLine,_ y:Int) {
            ctx.textPosition=CGPoint(x:round((160-length(line))/2),y:Double(y))
            CTLineDraw(line,ctx)
        }
        draw(line(formatted(date,"h:mm a"),16),40)
        let cleaned=title.split(whereSeparator:{$0.isWhitespace}).joined(separator:" ")
        let text=cleaned.isEmpty ? "Meeting" : String(cleaned.prefix(200))
        if length(line(text,21))<=158 {
            draw(line(text,21),12)
        } else {
            var part=""
            for ch in text {
                if length(line(part+String(ch),17))>156 {break}
                part.append(ch)
            }
            if let split=part.lastIndex(of:" "),part.distance(from:part.startIndex,to:split)>4 {
                part=String(part[..<split])
            }
            let rest=String(text.dropFirst(part.count)).trimmingCharacters(in:.whitespaces)
            draw(line(part,17),22)
            let last=line(rest,17)
            draw(CTLineCreateTruncatedLine(last,155,.end,line("…",17)) ?? last,5)
        }
        let bytes=ctx.data!.assumingMemoryBound(to:UInt8.self)
        var bits=Data(count:width*height/8)
        for i in 0..<(width*height) where bytes[i]<152 {
            bits[i/8] |= UInt8(128>>(i%8))
        }
        return bits
    }
}
extension Data {
    var hex: String {
        let digits = Array("0123456789abcdef".utf8)
        return String(decoding:flatMap{[digits[Int($0>>4)],digits[Int($0&15)]]},as:UTF8.self)
    }
}
