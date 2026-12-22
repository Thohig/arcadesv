// Three short trailers cut from the two films of the whole game (tools/film/make.sh): the same
// chase from the same seed, the web's picture and the Mac's, a step a picture at 50 a second.
// docs/FILMER.md, "Trailrar ur filmerna".
//
//   ur_filmen natt  <webb.mp4> <mac.mp4> <musik.wav> <ljud ut.wav>          "Hela natten på en minut"
//   ur_filmen forr  <webb.mp4> <mac.mp4> <musik.wav> <ljud ut.wav>          "Förr och nu"
//   ur_filmen kort N <webb.mp4> <mac.mp4> <musik.wav> <ljud ut.wav>         stående klipp nummer N
//
// The pictures go to stdout as tools/film/encode_stream.swift reads them (a 4-byte length and a
// JPEG each), the sound to the WAV (16-bit mono, 44.1 kHz): tools/trailer/make_ur_filmen.sh puts
// them together with encode_stream and mux.
//
// Where things are in the films: the web's picture of game step k is picture k + WEB_STEP0, the
// Mac's k + MAC_STEP0 (the films' logs: "första steget i bild"). Inside the play area the web shows
// the Mac's part of the level in its middle at the same height (index.html, frameView: SEEN_W 613
// of 460 high, 4:3), so the middle 1440 x 1080 of the web's picture is the Mac's picture.
import AVFoundation
import CoreGraphics
import CoreText
import Foundation
import ImageIO
import UniformTypeIdentifiers

let WEB_STEP0 = 2190, MAC_STEP0 = 1867, FPS = 50.0
let INK = CGColor(red: 0x2a / 255.0, green: 0x24 / 255.0, blue: 0x20 / 255.0, alpha: 1)
let CREAM = CGColor(red: 0xf4 / 255.0, green: 0xee / 255.0, blue: 0xdf / 255.0, alpha: 1)
let GOLD = CGColor(red: 0xd8 / 255.0, green: 0xa8 / 255.0, blue: 0x40 / 255.0, alpha: 1)
let RED = CGColor(red: 0xb8 / 255.0, green: 0x32 / 255.0, blue: 0x3a / 255.0, alpha: 1)
let TITLE = "Midsommarnattens tjuv"
let SUB = "Ett plattformsspel för två · Mac OS 7 och webbläsaren"
let URL_TEXT = "thohig.github.io/arcadesv"

var args = Array(CommandLine.arguments.dropFirst())
func fail(_ s: String) -> Never { FileHandle.standardError.write((s + "\n").data(using: .utf8)!); exit(2) }
guard args.count >= 5 else { fail("användning: ur_filmen natt|forr|kort N <webb.mp4> <mac.mp4> <musik.wav> <ljud.wav>") }
let mode = args.removeFirst()
let shortN = mode == "kort" ? Int(args.removeFirst()) ?? 0 : 0
let webURL = URL(fileURLWithPath: args[0]), macURL = URL(fileURLWithPath: args[1])
let musicPath = args[2], soundOut = args[3]

// ---------------------------------------------------------------- the films' pictures
final class Frames {
    let gen: AVAssetImageGenerator
    init(_ url: URL) {
        gen = AVAssetImageGenerator(asset: AVURLAsset(url: url))
        gen.requestedTimeToleranceBefore = .zero
        gen.requestedTimeToleranceAfter = .zero
        gen.appliesPreferredTrackTransform = true
    }
    func at(_ picture: Int) -> CGImage? {
        try? gen.copyCGImage(at: CMTime(value: CMTimeValue(picture * 2 + 1), timescale: 100), actualTime: nil)
    }
}
let web = Frames(webURL), mac = Frames(macURL)

// ---------------------------------------------------------------- drawing
let cs = CGColorSpaceCreateDeviceRGB()
func canvas(_ w: Int, _ h: Int) -> CGContext {
    let c = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0, space: cs,
                      bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue)!
    c.setFillColor(INK); c.fill(CGRect(x: 0, y: 0, width: w, height: h))
    c.interpolationQuality = .high
    return c
}
// y counts from the top, as in the game
func draw(_ c: CGContext, _ img: CGImage?, _ r: CGRect, crop: CGRect? = nil, sharp: Bool = false, alpha: CGFloat = 1) {
    guard var img = img else { return }
    if let crop = crop, let cut = img.cropping(to: crop) { img = cut }
    let H = CGFloat(c.height)
    c.saveGState()
    c.setAlpha(alpha)
    c.interpolationQuality = sharp ? .none : .high
    c.draw(img, in: CGRect(x: r.minX, y: H - r.maxY, width: r.width, height: r.height))
    c.restoreGState()
}
func fill(_ c: CGContext, _ r: CGRect, _ col: CGColor, alpha: CGFloat = 1) {
    let H = CGFloat(c.height)
    c.saveGState(); c.setAlpha(alpha); c.setFillColor(col)
    c.fill(CGRect(x: r.minX, y: H - r.maxY, width: r.width, height: r.height)); c.restoreGState()
}
// a line of text centred on x, its baseline at y (from the top), cream with an ink edge as in the game
func text(_ c: CGContext, _ s: String, _ size: CGFloat, x: CGFloat, y: CGFloat, color: CGColor = CREAM,
          italic: Bool = true, edge: CGFloat = 0, alpha: CGFloat = 1, align: CGFloat = 0.5) {
    let font = CTFontCreateWithName((italic ? "Georgia-Italic" : "Georgia") as CFString, size, nil)
    func line(_ fillCol: CGColor, stroke: CGFloat) -> CTLine {
        var a: [NSAttributedString.Key: Any] = [kCTFontAttributeName as NSAttributedString.Key: font,
                                               kCTForegroundColorAttributeName as NSAttributedString.Key: fillCol]
        if stroke > 0 { a[kCTStrokeWidthAttributeName as NSAttributedString.Key] = stroke; a[kCTStrokeColorAttributeName as NSAttributedString.Key] = INK }
        return CTLineCreateWithAttributedString(NSAttributedString(string: s, attributes: a))
    }
    let l = line(color, stroke: 0)
    let w = CTLineGetTypographicBounds(l, nil, nil, nil)
    let H = CGFloat(c.height)
    c.saveGState(); c.setAlpha(alpha)
    let p = CGPoint(x: x - CGFloat(w) * align, y: H - y)
    if edge > 0 {
        c.setLineJoin(.round)
        c.textPosition = p; CTLineDraw(line(INK, stroke: edge * 100 / size), c)
    }
    c.textPosition = p; CTLineDraw(l, c)
    c.restoreGState()
}
func rule(_ c: CGContext, x: CGFloat, y: CGFloat, w: CGFloat, alpha: CGFloat = 1) { fill(c, CGRect(x: x - w / 2, y: y, width: w, height: 4), GOLD, alpha: alpha) }

// the closing card: the title, what it is and where
func card(_ c: CGContext, alpha: CGFloat) {
    let W = CGFloat(c.width), H = CGFloat(c.height), s = min(W / 1920, H / 1080) * (W < H ? 1.6 : 1)
    fill(c, CGRect(x: 0, y: 0, width: W, height: H), INK, alpha: alpha)
    text(c, TITLE, 92 * s, x: W / 2, y: H / 2 - 20 * s, edge: 6 * s, alpha: alpha)
    rule(c, x: W / 2, y: H / 2 + 6 * s, w: 520 * s, alpha: alpha)
    text(c, SUB, 30 * s, x: W / 2, y: H / 2 + 70 * s, alpha: alpha)
    text(c, URL_TEXT, 40 * s, x: W / 2, y: H / 2 + 140 * s, color: GOLD, italic: false, alpha: alpha)
}

// ---------------------------------------------------------------- out
let stdout = FileHandle.standardOutput
var written = 0
func emit(_ c: CGContext) {
    let data = NSMutableData()
    let d = CGImageDestinationCreateWithData(data, UTType.jpeg.identifier as CFString, 1, nil)!
    CGImageDestinationAddImage(d, c.makeImage()!, [kCGImageDestinationLossyCompressionQuality: 0.93] as CFDictionary)
    CGImageDestinationFinalize(d)
    var n = UInt32(data.length).littleEndian
    stdout.write(Data(bytes: &n, count: 4)); stdout.write(data as Data)
    written += 1
}

// ---------------------------------------------------------------- sound
let RATE = 44100
var sound = [Float]()
func ensure(_ n: Int) { if sound.count < n { sound += [Float](repeating: 0, count: n - sound.count) } }
// the music (tools/ljud/music_wav.c: 8-bit mono at the Mac's 11127 Hz), from `from` seconds into it
func music(from: Double, seconds: Double, at: Double, gain: Float = 0.9) {
    guard let d = FileManager.default.contents(atPath: musicPath), d.count > 44 else { fail("ingen musik: \(musicPath)") }
    let rate = Double(d.withUnsafeBytes { $0.load(fromByteOffset: 24, as: UInt32.self) })
    let bytes = [UInt8](d.subdata(in: 44..<d.count))
    let n = Int(seconds * Double(RATE)), o = Int(at * Double(RATE))
    ensure(o + n)
    for i in 0..<n {
        let p = from * rate + Double(i) * rate / Double(RATE), k = Int(p), f = Float(p - Double(k))
        guard k + 1 < bytes.count else { break }
        let a = (Float(bytes[k]) - 128) / 128, b = (Float(bytes[k + 1]) - 128) / 128
        sound[o + i] += (a + (b - a) * f) * gain
    }
}
// the film's own sound (the web film's: the game's music and its sounds) from `from` seconds
func filmSound(from: Double, seconds: Double, at: Double) {
    let asset = AVURLAsset(url: webURL)
    guard let track = asset.tracks(withMediaType: .audio).first, let r = try? AVAssetReader(asset: asset) else { return }
    let out = AVAssetReaderTrackOutput(track: track, outputSettings: [AVFormatIDKey: kAudioFormatLinearPCM, AVSampleRateKey: RATE,
        AVNumberOfChannelsKey: 1, AVLinearPCMBitDepthKey: 16, AVLinearPCMIsFloatKey: false, AVLinearPCMIsBigEndianKey: false, AVLinearPCMIsNonInterleaved: false])
    r.add(out)
    r.timeRange = CMTimeRange(start: CMTime(seconds: from, preferredTimescale: 44100), duration: CMTime(seconds: seconds, preferredTimescale: 44100))
    r.startReading()
    var o = Int(at * Double(RATE))
    while let sb = out.copyNextSampleBuffer(), let bb = CMSampleBufferGetDataBuffer(sb) {
        var len = 0; var ptr: UnsafeMutablePointer<Int8>?
        CMBlockBufferGetDataPointer(bb, atOffset: 0, lengthAtOffsetOut: nil, totalLengthOut: &len, dataPointerOut: &ptr)
        guard let p = ptr else { continue }
        let n = len / 2
        ensure(o + n)
        p.withMemoryRebound(to: Int16.self, capacity: n) { s in for i in 0..<n { sound[o + i] += Float(s[i]) / 32768 } }
        o += n
    }
}
func fade(at: Double, seconds: Double, into: Bool) {
    let a = Int(at * Double(RATE)), n = Int(seconds * Double(RATE))
    for i in 0..<n where a + i < sound.count && a + i >= 0 { sound[a + i] *= into ? Float(i) / Float(n) : 1 - Float(i) / Float(n) }
    if !into { for i in (a + n)..<max(a + n, sound.count) { sound[i] = 0 } }
}
func writeSound(seconds: Double) {
    ensure(Int(seconds * Double(RATE)))
    let s = sound.prefix(Int(seconds * Double(RATE))).map { Int16(max(-1, min(1, $0)) * 32000) }
    var d = Data()
    func u32(_ v: UInt32) { var x = v.littleEndian; d.append(Data(bytes: &x, count: 4)) }
    func u16(_ v: UInt16) { var x = v.littleEndian; d.append(Data(bytes: &x, count: 2)) }
    d.append("RIFF".data(using: .ascii)!); u32(UInt32(36 + s.count * 2)); d.append("WAVEfmt ".data(using: .ascii)!)
    u32(16); u16(1); u16(1); u32(UInt32(RATE)); u32(UInt32(RATE * 2)); u16(2); u16(16)
    d.append("data".data(using: .ascii)!); u32(UInt32(s.count * 2))
    s.withUnsafeBytes { d.append(contentsOf: $0) }
    FileManager.default.createFile(atPath: soundOut, contents: d)
}

// ---------------------------------------------------------------- the trailers
let webSteps = Int(CMTimeGetSeconds(AVURLAsset(url: webURL).duration) * FPS)

switch mode {
case "natt":
    // "Hela natten på en minut": the title, then the whole chase about thirty times faster (the
    // pocket watch's hand goes from the moon to the sun), the end screen as it is, the card.
    // The music grows as the found sounds come in (music_wav: one instrument more every 14.4 s).
    let W = 1920, H = 1080
    let titleFrom = 30, titleN = 150 // 0.6-3.6 s: the title screen
    // SLUT: the picture the end screen comes at in the web film (endAt in build/film/webb/bild.mp4.json,
    // which make_ur_filmen.sh reads), so that a new film with another length is cut right too
    let slut = Int(ProcessInfo.processInfo.environment["SLUT"] ?? "") ?? 79250
    let chase0 = WEB_STEP0 + 4, chase1 = slut - 250, fastN = 2600 // 52 s
    let endFrom = slut + 70, endN = 200 // the end screen, 4 s
    let cardN = 175
    var t = 0
    for i in 0..<titleN { let c = canvas(W, H); draw(c, web.at(titleFrom + i), CGRect(x: 0, y: 0, width: W, height: H)); emit(c); t += 1 }
    for i in 0..<fastN {
        let c = canvas(W, H)
        let p = chase0 + Int(Double(i) * Double(chase1 - chase0) / Double(fastN))
        draw(c, web.at(p), CGRect(x: 0, y: 0, width: W, height: H))
        // the first seconds: what this is
        let a = i < 175 ? min(1, CGFloat(i) / 25, CGFloat(175 - i) / 25) : 0
        if a > 0 { text(c, "Hela natten på en minut", 54, x: CGFloat(W) / 2, y: 1000, edge: 5, alpha: a) }
        emit(c); t += 1
    }
    for i in 0..<endN { let c = canvas(W, H); draw(c, web.at(endFrom + i), CGRect(x: 0, y: 0, width: W, height: H)); emit(c); t += 1 }
    for i in 0..<cardN {
        let c = canvas(W, H)
        draw(c, web.at(endFrom + endN + i), CGRect(x: 0, y: 0, width: W, height: H))
        card(c, alpha: min(1, CGFloat(i) / 25)); emit(c); t += 1
    }
    let secs = Double(t) / FPS
    music(from: 0, seconds: secs, at: 0)
    fade(at: 0, seconds: 0.4, into: true)
    fade(at: secs - 2.0, seconds: 2.0, into: false)
    writeSound(seconds: secs)

case "forr":
    // "Förr och nu": the same moments on both computers; an edge sweeps across each, the Mac's
    // 8-bit picture on its left, the web's on its right. Mac times of the moments (seconds into
    // the Mac film), chosen inside the play area (not at a level's ends, not in a bonus level).
    let W = 1920, H = 1080, X0 = 240 // the 4:3 picture: 1440 x 1080 in the middle
    let moments: [Double] = [
        75, // Trädgården 1-1: vittror at the fence
        158, // the wheelbarrow down the hill
        335, // Skogen: the tit's nest box
        420, // Skogen 2-2, under the trees
        662, // Bäcken on the leaves
        700, // Tjärnen, by the water
        782, // Myren in the lantern's light
        870, // Myren, the will-o'-wisps
        1010, // Berget in the rain
        1200, // Berget, the roots
        1272, // the mine cart
        1430, // Kullen at dawn
    ]
    let shotN = 160, introN = 110, cardN = 175
    var t = 0
    for i in 0..<introN {
        let c = canvas(W, H)
        let a = min(1, CGFloat(i) / 20, CGFloat(introN - i) / 20)
        text(c, "Samma natt.", 76, x: CGFloat(W) / 2, y: 500, edge: 0, alpha: a)
        text(c, "Två datorer, trettio år isär.", 48, x: CGFloat(W) / 2, y: 590, alpha: a)
        emit(c); t += 1
    }
    for (k, m) in moments.enumerated() {
        let macPic = Int(m * FPS)
        let step = macPic - MAC_STEP0
        for i in 0..<shotN {
            let c = canvas(W, H)
            let r = CGRect(x: X0, y: 0, width: 1440, height: 1080)
            let wImg = web.at(step + WEB_STEP0 + i), mImg = mac.at(macPic + i)
            // the edge: eased from one side to the other, the other way every second shot
            var u = Double(i) / Double(shotN - 1); u = u * u * (3 - 2 * u)
            let f = 0.08 + 0.84 * (k % 2 == 0 ? u : 1 - u)
            let ex = CGFloat(X0) + 1440 * CGFloat(f)
            draw(c, wImg, r, crop: CGRect(x: 240, y: 0, width: 1440, height: 1080))
            if let mi = mImg {
                let H2 = CGFloat(H)
                c.saveGState(); c.clip(to: CGRect(x: CGFloat(X0), y: 0, width: ex - CGFloat(X0), height: H2))
                c.interpolationQuality = .none
                c.draw(mi, in: CGRect(x: CGFloat(X0), y: 0, width: 1440, height: 1080))
                c.restoreGState()
            }
            fill(c, CGRect(x: ex - 2, y: 0, width: 4, height: CGFloat(H)), GOLD)
            // the pillars: which is which
            fill(c, CGRect(x: 0, y: 0, width: X0, height: H), INK)
            fill(c, CGRect(x: X0 + 1440, y: 0, width: X0, height: H), INK)
            text(c, "Förr", 46, x: CGFloat(X0) / 2, y: 500, edge: 0)
            text(c, "Mac OS 7", 30, x: CGFloat(X0) / 2, y: 548, color: GOLD, italic: false)
            text(c, "Nu", 46, x: CGFloat(W - X0 / 2), y: 500, edge: 0)
            text(c, "webbläsaren", 30, x: CGFloat(W - X0 / 2), y: 548, color: GOLD, italic: false)
            emit(c); t += 1
        }
    }
    let last = Int((moments.last ?? 0) * FPS) + shotN
    for i in 0..<cardN {
        let c = canvas(W, H)
        draw(c, web.at(last - MAC_STEP0 + WEB_STEP0 + i), CGRect(x: X0, y: 0, width: 1440, height: 1080), crop: CGRect(x: 240, y: 0, width: 1440, height: 1080))
        card(c, alpha: min(1, CGFloat(i) / 25)); emit(c); t += 1
    }
    let secs = Double(t) / FPS
    music(from: 57.6, seconds: secs, at: 0)
    fade(at: 0, seconds: 0.6, into: true)
    fade(at: secs - 2.0, seconds: 2.0, into: false)
    writeSound(seconds: secs)

case "kort":
    // Standing clips for sharing, 1080 x 1920: the title above, the play (the web's 4:3 middle)
    // in the middle, what happens and where to play below. Web film times in seconds.
    let clips: [(Double, Double, String)] = [
        (0.5, 12, "Mosslurven vet att du tittar."), // the title: he teases the camera, knocks on the glass
        (95, 12, "Ibland blir natten en mardröm."), // Trädgården 1-1: the dream begins
        (1287, 10, "Han hoppade av! Efter honom!"), // the mine cart's end
        (1514, 12, "Alla väsen kommer till festen."), // the feast at the maypole
    ]
    guard shortN >= 0 && shortN < clips.count else { fail("klipp 0–\(clips.count - 1)") }
    let (from, secs, caption) = clips[shortN]
    let W = 1080, H = 1920, n = Int(secs * FPS), cardN = 150
    let pic = CGRect(x: 0, y: 520, width: 1080, height: 810)
    var t = 0
    func frame(_ c: CGContext, _ i: Int) {
        draw(c, web.at(Int(from * FPS) + i), pic, crop: CGRect(x: 240, y: 0, width: 1440, height: 1080))
        fill(c, CGRect(x: 0, y: pic.minY - 4, width: 1080, height: 4), GOLD)
        fill(c, CGRect(x: 0, y: pic.maxY, width: 1080, height: 4), GOLD)
        text(c, TITLE, 84, x: 540, y: 250, edge: 6)
        rule(c, x: 540, y: 282, w: 480)
        text(c, caption, 50, x: 540, y: 440)
        text(c, "Spela gratis i webbläsaren", 46, x: 540, y: 1480)
        text(c, URL_TEXT, 52, x: 540, y: 1560, color: GOLD, italic: false)
        text(c, "Bäst på en dator med tangentbord · för en eller två", 32, x: 540, y: 1660)
    }
    for i in 0..<n { let c = canvas(W, H); frame(c, i); emit(c); t += 1 }
    for i in 0..<cardN { let c = canvas(W, H); frame(c, n + i); card(c, alpha: min(1, CGFloat(i) / 20)); emit(c); t += 1 }
    let total = Double(t) / FPS
    filmSound(from: from, seconds: total, at: 0)
    fade(at: 0, seconds: 0.3, into: true)
    fade(at: total - 1.5, seconds: 1.5, into: false)
    writeSound(seconds: total)

default:
    fail("okänt läge: \(mode)")
}
FileHandle.standardError.write("\(mode): \(written) bilder\n".data(using: .utf8)!)
_ = webSteps
