// Cuts the trailer "Midsommarnattens tjuv – Välj två" together (docs/planer/PLAN_TRAILER2.md) after
// tools/trailer/klipp.txt: the Blender scenes (PNG pictures), the web's films of the game shots
// (tools/trailer/record2.mjs), the Mac's film of the split shot (msnt_trailer2 mac), the
// captions, the title and the sound msnt_trailer2 mixed for the same cut. 1920 x 1080 at 50
// pictures a second, H.264 and AAC, with AVFoundation only (no ffmpeg).
//   compose <klipp.txt> <blender dir> <web dir> <mac dir> <ljud.wav> <out.mp4> [--snabb]
// The third trailer ("Papperteatern", docs/planer/PLAN_TRAILER3.md, tools/trailer/klipp3.txt) cuts
// with the same tool: its game shots are filmed in 2,5D (spel3d, the same as spel here), one
// while the depth is turned (djup: the film d<nn>.mp4) and one as a sweep from the SVG picture
// (s<nn>.mp4) to the 2,5D one (k<nn>.mp4) behind a gold edge (svep).
// A Blender scene that is not there yet is drawn as a dark card with its name, so the trailer
// can be cut and watched before the scenes are made. --snabb: every other picture (25 a
// second), to look at the cut quickly.
import AVFoundation
import AppKit
import CoreText
import CoreImage

let args = CommandLine.arguments.filter { $0 != "--snabb" }
let quick = CommandLine.arguments.contains("--snabb")
guard args.count >= 7 else {
    FileHandle.standardError.write("användning: compose <klipp.txt> <blender-mapp> <webb-mapp> <mac-mapp> <ljud.wav> <ut.mp4> [--snabb]\n".data(using: .utf8)!)
    exit(2)
}
let cutPath = args[1], blenderDir = args[2], webDir = args[3], macDir = args[4], wavPath = args[5], outPath = args[6]
let W = 1920, H = 1080, FPS = 50
let step = quick ? 2 : 1 // pictures of the cut per picture written
let outFPS = FPS / step

func fail(_ s: String) -> Never { FileHandle.standardError.write((s + "\n").data(using: .utf8)!); exit(1) }

// ---------- the cut ----------

enum Kind { case blender(String), game(Int), split(Int), depth(Int), sweep(Int), black, card(String) }
struct Segment { var kind: Kind; var start = 0.0, secs = 0.0, from = 0.0, fadeIn = 0.0, fadeOut = 0.0, lines: [String] = [], note = "" }
enum OverlayKind { case caption(String), labels, title(String?), bubble(String, String) }
struct Overlay { var kind: OverlayKind; var from: Double, to: Double }

var segments: [Segment] = [], overlays: [Overlay] = []
var gameName = "Midsommarnattens tjuv" // a "namn" line changes it
var t = 0.0
for (n, raw) in (try! String(contentsOfFile: cutPath, encoding: .utf8)).components(separatedBy: "\n").enumerated() {
    let line = raw.trimmingCharacters(in: .whitespaces)
    if line.isEmpty || line.hasPrefix("#") { continue }
    var words = line.split(separator: " ").map(String.init)
    let quoted: String? = line.firstIndex(of: "\"").map { a in String(line[line.index(after: a)..<line.lastIndex(of: "\"")!]) }
    func num(_ i: Int) -> Double { guard i < words.count, let v = Double(words[i]) else { fail("\(cutPath):\(n + 1): saknar ett tal") }; return v }
    func opt(_ key: String) -> Double { words.first { $0.hasPrefix(key + "=") }.flatMap { Double($0.dropFirst(key.count + 1)) } ?? 0 }
    switch words[0] {
    case "version", "jul", "nymusik": break // the sound's (tools/trailer/trailer2.c)
    case "blender", "spel", "spel3d", "djup", "svep", "delad", "svart", "textkort":
        var s = Segment(kind: .black)
        switch words[0] {
        case "blender": s.kind = .blender(words[1]); s.secs = num(2)
        case "spel", "spel3d": s.kind = .game(Int(words[1])!); s.secs = num(2)
        case "djup": s.kind = .depth(Int(words[1])!); s.secs = num(2)
        case "svep": s.kind = .sweep(Int(words[1])!); s.secs = num(2)
        case "delad": s.kind = .split(Int(words[1])!); s.secs = num(2)
        case "textkort": s.kind = .card(quoted ?? ""); s.secs = num(1)
        default: s.secs = num(1)
        }
        if let i = words.firstIndex(of: "från") { s.from = num(i + 1) }
        s.fadeIn = opt("in"); s.fadeOut = opt("ut")
        s.start = t; t += s.secs
        segments.append(s)
    case "rad", "fotnot":
        guard let last = segments.indices.last, case .card = segments[last].kind else { fail("\(cutPath):\(n + 1): \(words[0]) utan textkort före") }
        if words[0] == "rad" { segments[last].lines.append(quoted ?? "") } else { segments[last].note = quoted ?? "" }
    case "skylt": overlays.append(Overlay(kind: .caption(quoted ?? ""), from: num(1), to: num(2)))
    case "etiketter": overlays.append(Overlay(kind: .labels, from: num(1), to: num(2)))
    case "titel": overlays.append(Overlay(kind: .title(quoted), from: num(1), to: num(2)))
    case "bubbla": overlays.append(Overlay(kind: .bubble(words[3], quoted ?? ""), from: num(1), to: num(2)))
    case "namn": gameName = quoted ?? gameName // the title's name (the English trailer)
    case "musik": break // the sound's (tools/trailer/trailer2.c)
    default: fail("\(cutPath):\(n + 1): okänd rad: \(words[0])")
    }
    words.removeAll()
}
let total = Int((t * Double(FPS)).rounded())
print("\(segments.count) segment, \(String(format: "%.2f", t)) s, \(total) bilder")

// ---------- the pictures ----------

let rgb = CGColorSpaceCreateDeviceRGB()
func image(_ path: String) -> CGImage? { NSImage(contentsOfFile: path)?.cgImage(forProposedRect: nil, context: nil, hints: nil) }

// a film read picture by picture from `from` seconds on
final class Film {
    let reader: AVAssetReader, out: AVAssetReaderTrackOutput
    var last: CGImage?
    init?(_ path: String, from: Double) {
        guard FileManager.default.fileExists(atPath: path) else { return nil }
        let asset = AVURLAsset(url: URL(fileURLWithPath: path))
        guard let track = asset.tracks(withMediaType: .video).first, let r = try? AVAssetReader(asset: asset) else { return nil }
        reader = r
        out = AVAssetReaderTrackOutput(track: track, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA])
        reader.timeRange = CMTimeRange(start: CMTime(seconds: from, preferredTimescale: 600), duration: .positiveInfinity)
        reader.add(out)
        reader.startReading()
    }
    func next() -> CGImage? {
        guard let sb = out.copyNextSampleBuffer(), let pb = CMSampleBufferGetImageBuffer(sb) else { return last }
        CVPixelBufferLockBaseAddress(pb, .readOnly)
        defer { CVPixelBufferUnlockBaseAddress(pb, .readOnly) }
        let ctx = CGContext(data: CVPixelBufferGetBaseAddress(pb), width: CVPixelBufferGetWidth(pb), height: CVPixelBufferGetHeight(pb),
                            bitsPerComponent: 8, bytesPerRow: CVPixelBufferGetBytesPerRow(pb), space: rgb,
                            bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
        last = ctx.makeImage()
        return last
    }
}

// a Blender scene: its PNG pictures, at 25 or 50 a second (told by how many there are)
final class Scene {
    let files: [String], perSecond: Int, name: String
    init(_ name: String, secs: Double) {
        self.name = name
        let dir = blenderDir + "/" + name
        files = ((try? FileManager.default.contentsOfDirectory(atPath: dir)) ?? []).filter { $0.hasSuffix(".png") }.sorted().map { dir + "/" + $0 }
        perSecond = Double(files.count) >= secs * 50 - 1 ? 50 : 25
        if files.isEmpty { print("  (ingen Blender-scen \(name): en platshållare)") }
        else if Double(files.count) < secs * Double(perSecond) - 0.5 { print("  (Blender-scenen \(name) har \(files.count) bilder, \(Int(secs * Double(perSecond))) behövs: den sista står kvar)") }
    }
    var cache: (Int, CGImage)?
    func picture(at local: Double) -> CGImage? {
        if files.isEmpty { return nil }
        let i = min(files.count - 1, Int(local * Double(perSecond) + 1e-6))
        if let c = cache, c.0 == i { return c.1 }
        let im = image(files[i])
        if let im = im { cache = (i, im) }
        return im
    }
}

func font(_ name: String, _ size: CGFloat) -> CTFont { CTFontCreateWithName(name as CFString, size, nil) }
let cream = CGColor(red: 0.984, green: 0.953, blue: 0.875, alpha: 1)

// a line of text centred at x, its baseline at y (from the bottom), with a soft shadow
func text(_ ctx: CGContext, _ s: String, _ f: CTFont, x: CGFloat, y: CGFloat, alpha: CGFloat, color: CGColor = cream) {
    let attr = NSAttributedString(string: s, attributes: [.font: f, .foregroundColor: color.copy(alpha: alpha)!])
    let line = CTLineCreateWithAttributedString(attr)
    let w = CTLineGetTypographicBounds(line, nil, nil, nil)
    ctx.saveGState()
    ctx.setShadow(offset: CGSize(width: 0, height: -3), blur: 12, color: CGColor(gray: 0, alpha: 0.75 * alpha))
    ctx.textPosition = CGPoint(x: x - CGFloat(w) / 2, y: y)
    CTLineDraw(line, ctx)
    ctx.restoreGState()
}

// a caption, broken into lines that fit, at the foot of the picture
func caption(_ ctx: CGContext, _ s: String, alpha: CGFloat) {
    let f = font("Georgia-Italic", 58)
    var lines: [String] = [], cur = ""
    for word in s.split(separator: " ") {
        let tryLine = cur.isEmpty ? String(word) : cur + " " + word
        let w = CTLineGetTypographicBounds(CTLineCreateWithAttributedString(NSAttributedString(string: tryLine, attributes: [.font: f])), nil, nil, nil)
        if w > 1500 && !cur.isEmpty { lines.append(cur); cur = String(word) } else { cur = tryLine }
    }
    if !cur.isEmpty { lines.append(cur) }
    // a dark band under the words, faint, so they read over any picture
    let top = 96 + CGFloat(lines.count) * 74
    let band = CGGradient(colorsSpace: rgb, colors: [CGColor(gray: 0, alpha: 0.55 * alpha), CGColor(gray: 0, alpha: 0)] as CFArray, locations: [0, 1])!
    ctx.drawLinearGradient(band, start: CGPoint(x: 0, y: 0), end: CGPoint(x: 0, y: top + 60), options: [])
    for (i, l) in lines.enumerated() { text(ctx, l, f, x: CGFloat(W) / 2, y: 92 + CGFloat(lines.count - 1 - i) * 74, alpha: alpha) }
}

func placeholder(_ ctx: CGContext, _ name: String, _ local: Double) {
    let g = CGGradient(colorsSpace: rgb, colors: [CGColor(red: 0.10, green: 0.13, blue: 0.22, alpha: 1), CGColor(red: 0.03, green: 0.04, blue: 0.08, alpha: 1)] as CFArray, locations: [0, 1])!
    ctx.drawLinearGradient(g, start: CGPoint(x: 0, y: CGFloat(H)), end: CGPoint(x: 0, y: 0), options: [])
    text(ctx, "Blender: \(name)", font("Georgia-Italic", 64), x: CGFloat(W) / 2, y: CGFloat(H) / 2, alpha: 0.8)
    text(ctx, String(format: "%.1f s", local), font("Georgia", 34), x: CGFloat(W) / 2, y: CGFloat(H) / 2 - 70, alpha: 0.5)
}

// ---------- the writer ----------

try? FileManager.default.removeItem(atPath: outPath)
let writer = try! AVAssetWriter(outputURL: URL(fileURLWithPath: outPath), fileType: .mp4)
let vIn = AVAssetWriterInput(mediaType: .video, outputSettings: [
    AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: W, AVVideoHeightKey: H,
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: quick ? 8_000_000 : 24_000_000, AVVideoMaxKeyFrameIntervalKey: outFPS * 2,
                                      AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel],
])
vIn.expectsMediaDataInRealTime = false
let adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: vIn, sourcePixelBufferAttributes: [
    kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA, kCVPixelBufferWidthKey as String: W, kCVPixelBufferHeightKey as String: H,
])
writer.add(vIn)
let rate = 44100
let wav = try! Data(contentsOf: URL(fileURLWithPath: wavPath))
var pcm = wav.subdata(in: 44..<wav.count)
let chans = Int(wav[22]) // mono, or stereo with the web's new music ("nymusik")
let keep = total * rate / FPS * 2 * chans
if pcm.count > keep { pcm = pcm.prefix(keep) }
let aIn = AVAssetWriterInput(mediaType: .audio, outputSettings: [AVFormatIDKey: kAudioFormatMPEG4AAC, AVSampleRateKey: rate, AVNumberOfChannelsKey: chans, AVEncoderBitRateKey: chans == 2 ? 256_000 : 192_000])
aIn.expectsMediaDataInRealTime = false
writer.add(aIn)
writer.startWriting()
writer.startSession(atSourceTime: .zero)

// what each segment reads from, opened as the cut comes to it
var films: [Int: Film] = [:], macFilms: [Int: Film] = [:], scenes: [Int: Scene] = [:]
func shotFile(_ dir: String, _ shot: Int, _ name: String = "k") -> String { dir + String(format: "/%@%02d.mp4", name, shot) }
var svgFilms: [Int: Film] = [:]
let gold = CGColor(red: 0.93, green: 0.76, blue: 0.36, alpha: 1)
// The puppets' heads in a Blender scene, picture by picture (papperteater.py writes ankare.json:
// 0–1 across and from the bottom), for the speech bubbles
var anchors: [String: (fps: Double, dolls: [String: [[Double]]])] = [:]
func anchor(_ scene: String, _ doll: String, _ local: Double) -> CGPoint? {
    if anchors[scene] == nil {
        guard let d = try? Data(contentsOf: URL(fileURLWithPath: blenderDir + "/" + scene + "/ankare.json")),
              let j = try? JSONSerialization.jsonObject(with: d) as? [String: Any],
              let dolls = j["dockor"] as? [String: [[Double]]] else { return nil }
        anchors[scene] = ((j["fps"] as? Double) ?? 25, dolls)
    }
    guard let a = anchors[scene], let list = a.dolls[doll], !list.isEmpty else { return nil }
    let p = list[max(0, min(list.count - 1, Int(local * a.fps + 1e-6)))]
    return CGPoint(x: p[0] * Double(W), y: p[1] * Double(H))
}
let ink = CGColor(red: 0.165, green: 0.141, blue: 0.125, alpha: 1)
// a speech bubble over the head at `head`: paper with an ink line, a tail down to the head, the
// words in ink; it pops up a little as it comes
func bubble(_ ctx: CGContext, _ s: String, head: CGPoint, alpha: CGFloat) {
    let f = font("Georgia", 40), maxW: CGFloat = 600, lineH: CGFloat = 50, pad: CGFloat = 30
    var lines: [String] = [], cur = ""
    func width(_ t: String) -> CGFloat { CGFloat(CTLineGetTypographicBounds(CTLineCreateWithAttributedString(NSAttributedString(string: t, attributes: [.font: f])), nil, nil, nil)) }
    for word in s.split(separator: " ") {
        let tryLine = cur.isEmpty ? String(word) : cur + " " + word
        if width(tryLine) > maxW && !cur.isEmpty { lines.append(cur); cur = String(word) } else { cur = tryLine }
    }
    if !cur.isEmpty { lines.append(cur) }
    let w = (lines.map(width).max() ?? 0) + 2 * pad, h = CGFloat(lines.count) * lineH + 2 * pad - 8
    let gap: CGFloat = 70 // from the head to the bubble's lower edge
    var x = head.x - w / 2 + (head.x < CGFloat(W) / 2 ? 60 : -60)
    x = max(40, min(CGFloat(W) - 40 - w, x))
    var y = head.y + gap
    y = min(CGFloat(H) - 30 - h, y)
    let pop = 0.92 + 0.08 * alpha
    ctx.saveGState()
    ctx.setAlpha(alpha)
    ctx.translateBy(x: head.x, y: head.y)
    ctx.scaleBy(x: pop, y: pop)
    ctx.translateBy(x: -head.x, y: -head.y)
    let box = CGRect(x: x, y: y, width: w, height: h)
    let path = CGMutablePath()
    path.addRoundedRect(in: box, cornerWidth: 28, cornerHeight: 28)
    // the tail: from the lower edge, over the head, down towards it
    let tx = max(box.minX + 50, min(box.maxX - 50, head.x))
    let tail = CGMutablePath()
    tail.move(to: CGPoint(x: tx - 22, y: box.minY + 2))
    tail.addLine(to: CGPoint(x: head.x + (head.x < tx ? -4 : 4), y: head.y + 16))
    tail.addLine(to: CGPoint(x: tx + 22, y: box.minY + 2))
    ctx.setShadow(offset: CGSize(width: 0, height: -6), blur: 16, color: CGColor(gray: 0, alpha: 0.45))
    ctx.setFillColor(CGColor(red: 0.984, green: 0.965, blue: 0.918, alpha: 1))
    ctx.addPath(path); ctx.addPath(tail); ctx.fillPath()
    ctx.setShadow(offset: .zero, blur: 0, color: nil)
    ctx.setStrokeColor(ink); ctx.setLineWidth(4); ctx.setLineJoin(.round)
    ctx.addPath(path); ctx.strokePath()
    ctx.addPath(tail); ctx.strokePath()
    // the seam between the tail and the bubble, painted over
    ctx.setFillColor(CGColor(red: 0.984, green: 0.965, blue: 0.918, alpha: 1))
    ctx.fill(CGRect(x: tx - 19, y: box.minY - 1, width: 38, height: 6))
    for (i, l) in lines.enumerated() {
        let attr = NSAttributedString(string: l, attributes: [.font: f, .foregroundColor: ink])
        let line = CTLineCreateWithAttributedString(attr)
        ctx.textPosition = CGPoint(x: box.midX - width(l) / 2, y: box.maxY - pad - 32 - CGFloat(i) * lineH)
        CTLineDraw(line, ctx)
    }
    ctx.restoreGState()
}
// the text cards' picture behind: the last picture before them, sharp and blurred and darkened
var cardBack: (sharp: CGImage, soft: CGImage)?
func softened(_ im: CGImage) -> CGImage {
    let ci = CIImage(cgImage: im).clampedToExtent().applyingGaussianBlur(sigma: 22).cropped(to: CGRect(x: 0, y: 0, width: im.width, height: im.height))
    return CIContext().createCGImage(ci, from: ci.extent)!
}
// a text card: a heading, a gold line, and lines that come one after the other
func drawCard(_ ctx: CGContext, _ s: Segment, _ heading: String, local: Double, since: Double) {
    let full = CGRect(x: 0, y: 0, width: W, height: H)
    let u = CGFloat(min(1, since / 0.8))
    if let b = cardBack {
        ctx.interpolationQuality = .high
        ctx.draw(b.sharp, in: full)
        ctx.setAlpha(u); ctx.draw(b.soft, in: full); ctx.setAlpha(1)
    }
    ctx.setFillColor(CGColor(red: 0.02, green: 0.03, blue: 0.07, alpha: 0.74 * u))
    ctx.fill(full)
    let out = CGFloat(min(1, max(0, (s.secs - local) / 0.4)))
    func shown(_ at: Double) -> CGFloat { CGFloat(min(1, max(0, (local - at) / 0.4))) * out }
    let n = s.lines.count, gap: CGFloat = 70
    let top = CGFloat(H) / 2 + CGFloat(n) * gap / 2 + 90
    text(ctx, heading, font("Georgia-BoldItalic", 76), x: CGFloat(W) / 2, y: top + 40, alpha: shown(0.2))
    let a = shown(0.4)
    ctx.setFillColor(gold.copy(alpha: a)!)
    ctx.fill(CGRect(x: CGFloat(W) / 2 - 260 * a, y: top - 4, width: 520 * a, height: 4))
    for (i, l) in s.lines.enumerated() {
        text(ctx, l, font("Georgia", 42), x: CGFloat(W) / 2, y: top - 90 - CGFloat(i) * gap, alpha: shown(0.8 + 0.45 * Double(i)))
    }
    if !s.note.isEmpty {
        text(ctx, s.note, font("Georgia-Italic", 34), x: CGFloat(W) / 2, y: 110, alpha: shown(0.8 + 0.45 * Double(n)) * 0.85, color: gold)
    }
}

func draw(_ ctx: CGContext, frame: Int) {
    let time = Double(frame) / Double(FPS)
    ctx.setFillColor(gray: 0, alpha: 1)
    ctx.fill(CGRect(x: 0, y: 0, width: W, height: H))
    guard let si = segments.lastIndex(where: { $0.start <= time + 1e-9 }) else { return }
    let s = segments[si], local = time - s.start
    let full = CGRect(x: 0, y: 0, width: W, height: H)
    switch s.kind {
    case .blender(let name):
        if scenes[si] == nil { scenes[si] = Scene(name, secs: s.secs) }
        if let im = scenes[si]!.picture(at: local) { ctx.interpolationQuality = .high; ctx.draw(im, in: full) }
        else { placeholder(ctx, name, local) }
    case .game(let shot):
        if films[si] == nil { films[si] = Film(shotFile(webDir, shot), from: s.from) ?? { fail("inget webbklipp \(shotFile(webDir, shot))") }() }
        var im: CGImage?
        for _ in 0..<step { im = films[si]!.next() }
        if let im = im { ctx.interpolationQuality = .high; ctx.draw(im, in: full) }
    case .depth(let shot):
        if films[si] == nil { films[si] = Film(shotFile(webDir, shot, "d"), from: s.from) ?? { fail("inget djupklipp \(shotFile(webDir, shot, "d"))") }() }
        var im: CGImage?
        for _ in 0..<step { im = films[si]!.next() }
        if let im = im { ctx.interpolationQuality = .high; ctx.draw(im, in: full) }
    case .sweep(let shot):
        // the 2,5D picture left of the edge, the SVG one right of it; the edge eased across
        if films[si] == nil { films[si] = Film(shotFile(webDir, shot), from: s.from) ?? { fail("inget webbklipp \(shotFile(webDir, shot))") }() }
        if svgFilms[si] == nil { svgFilms[si] = Film(shotFile(webDir, shot, "s"), from: s.from) ?? { fail("inget SVG-klipp \(shotFile(webDir, shot, "s"))") }() }
        var deep: CGImage?, flat: CGImage?
        for _ in 0..<step { deep = films[si]!.next(); flat = svgFilms[si]!.next() }
        var u = min(1, max(0, (local - 0.3) / max(0.1, s.secs - 0.8)))
        u = u * u * (3 - 2 * u)
        let ex = CGFloat(W) * CGFloat(-0.02 + 1.04 * u)
        ctx.interpolationQuality = .high
        if let flat = flat { ctx.draw(flat, in: full) }
        if let deep = deep, ex > 0 {
            ctx.saveGState(); ctx.clip(to: CGRect(x: 0, y: 0, width: ex, height: CGFloat(H))); ctx.draw(deep, in: full); ctx.restoreGState()
        }
        if ex > -10 && ex < CGFloat(W) + 10 {
            ctx.saveGState()
            ctx.setShadow(offset: .zero, blur: 18, color: gold.copy(alpha: 0.9)!)
            ctx.setFillColor(gold)
            ctx.fill(CGRect(x: ex - 3, y: 0, width: 6, height: CGFloat(H)))
            ctx.restoreGState()
        }
    case .split(let shot):
        if films[si] == nil { films[si] = Film(shotFile(webDir, shot), from: s.from) ?? { fail("inget webbklipp \(shotFile(webDir, shot))") }() }
        if macFilms[si] == nil { macFilms[si] = Film(shotFile(macDir, shot), from: s.from) ?? { fail("inget Mac-klipp \(shotFile(macDir, shot))") }() }
        var web: CGImage?, mac: CGImage?
        for _ in 0..<step { web = films[si]!.next(); mac = macFilms[si]!.next() }
        // each half 960 wide: the Mac's 4:3 picture 960 x 720, the web's 16:9 960 x 540, both in the middle
        ctx.setFillColor(CGColor(red: 0.04, green: 0.05, blue: 0.09, alpha: 1))
        ctx.fill(full)
        if let mac = mac { ctx.interpolationQuality = .none; ctx.draw(mac, in: CGRect(x: 0, y: 180, width: 960, height: 720)) }
        if let web = web { ctx.interpolationQuality = .high; ctx.draw(web, in: CGRect(x: 960, y: 270, width: 960, height: 540)) }
        ctx.setFillColor(cream.copy(alpha: 0.85)!)
        ctx.fill(CGRect(x: 958, y: 0, width: 4, height: H))
    case .black: break
    case .card(let heading):
        // the cards in a row share their picture: it softens once, from the first card on
        var first = si
        while first > 0, case .card = segments[first - 1].kind { first -= 1 }
        drawCard(ctx, s, heading, local: local, since: time - segments[first].start)
    }
    // the last picture before a text card (without the overlays) is the card's picture behind
    if cardBack == nil, si + 1 < segments.count, case .card = segments[si + 1].kind, s.secs - local <= Double(step) / Double(FPS) + 1e-6,
       let im = ctx.makeImage() {
        cardBack = (im, softened(im))
    }
    // fades to and from black
    var dark = 0.0
    if s.fadeIn > 0 && local < s.fadeIn { dark = 1 - local / s.fadeIn }
    if s.fadeOut > 0 && s.secs - local < s.fadeOut { dark = max(dark, 1 - (s.secs - local) / s.fadeOut) }
    // the overlays, each faded in and out over a quarter of a second
    for o in overlays where time >= o.from && time < o.to {
        let a = CGFloat(min(1, (time - o.from) / 0.25, (o.to - time) / 0.25))
        switch o.kind {
        case .caption(let s): caption(ctx, s, alpha: a)
        case .bubble(let doll, let words):
            if case .blender(let name) = s.kind, let head = anchor(name, doll, local),
               head.x > -100, head.x < CGFloat(W) + 100 { bubble(ctx, words, head: head, alpha: CGFloat(min(1, (time - o.from) / 0.18, (o.to - time) / 0.18))) }
        case .labels:
            text(ctx, "Mac OS 7 · 1995", font("Georgia-Italic", 40), x: 480, y: 960, alpha: a)
            text(ctx, "Webbläsaren · i dag", font("Georgia-Italic", 40), x: 1440, y: 960, alpha: a)
        case .title(let under):
            let g = CGGradient(colorsSpace: rgb, colors: [CGColor(gray: 0, alpha: 0.62 * a), CGColor(gray: 0, alpha: 0.2 * a)] as CFArray, locations: [0, 1])!
            ctx.drawRadialGradient(g, startCenter: CGPoint(x: W / 2, y: H / 2), startRadius: 0, endCenter: CGPoint(x: W / 2, y: H / 2), endRadius: 1100, options: [.drawsAfterEndLocation])
            text(ctx, gameName, font("Georgia-BoldItalic", gameName.count > 24 ? 104 : 124), x: CGFloat(W) / 2, y: 590, alpha: a)
            let b = CGFloat(min(1, max(0, (time - o.from - 0.5) / 0.4)))
            text(ctx, under ?? "Ett plattformsspel för två · Mac OS 7 och webbläsaren", font("Georgia-Italic", 46), x: CGFloat(W) / 2, y: 480, alpha: a * b)
            text(ctx, "thohig.github.io/arcadesv", font("Georgia", 42), x: CGFloat(W) / 2, y: 400, alpha: a * b)
        }
    }
    if dark > 0 { ctx.setFillColor(gray: 0, alpha: CGFloat(dark)); ctx.fill(full) }
}

let done = DispatchGroup()
var frame = 0
let started = Date()
done.enter()
vIn.requestMediaDataWhenReady(on: DispatchQueue(label: "video")) {
    while vIn.isReadyForMoreMediaData && frame < total {
        autoreleasepool {
            var pb: CVPixelBuffer?
            CVPixelBufferPoolCreatePixelBuffer(nil, adaptor.pixelBufferPool!, &pb)
            CVPixelBufferLockBaseAddress(pb!, [])
            let ctx = CGContext(data: CVPixelBufferGetBaseAddress(pb!), width: W, height: H, bitsPerComponent: 8,
                                bytesPerRow: CVPixelBufferGetBytesPerRow(pb!), space: rgb,
                                bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
            draw(ctx, frame: frame)
            CVPixelBufferUnlockBaseAddress(pb!, [])
            adaptor.append(pb!, withPresentationTime: CMTime(value: CMTimeValue(frame / step), timescale: CMTimeScale(outFPS)))
        }
        frame += step
        if frame % 500 < step { print("  \(frame)/\(total) bilder (\(Int(Date().timeIntervalSince(started))) s)") }
    }
    if frame >= total { vIn.markAsFinished(); done.leave() }
}

var asbd = AudioStreamBasicDescription(mSampleRate: Float64(rate), mFormatID: kAudioFormatLinearPCM,
                                       mFormatFlags: kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked,
                                       mBytesPerPacket: UInt32(2 * chans), mFramesPerPacket: 1, mBytesPerFrame: UInt32(2 * chans), mChannelsPerFrame: UInt32(chans),
                                       mBitsPerChannel: 16, mReserved: 0)
var afmt: CMAudioFormatDescription?
CMAudioFormatDescriptionCreate(allocator: nil, asbd: &asbd, layoutSize: 0, layout: nil, magicCookieSize: 0, magicCookie: nil, extensions: nil, formatDescriptionOut: &afmt)
let totalSamples = pcm.count / (2 * chans)
var audioAt = 0
done.enter()
aIn.requestMediaDataWhenReady(on: DispatchQueue(label: "audio")) {
    while aIn.isReadyForMoreMediaData && audioAt < totalSamples {
        let n = min(4096, totalSamples - audioAt)
        var block: CMBlockBuffer?
        CMBlockBufferCreateWithMemoryBlock(allocator: nil, memoryBlock: nil, blockLength: n * 2 * chans, blockAllocator: nil,
                                           customBlockSource: nil, offsetToData: 0, dataLength: n * 2 * chans, flags: 0, blockBufferOut: &block)
        pcm.withUnsafeBytes { raw in
            _ = CMBlockBufferReplaceDataBytes(with: raw.baseAddress! + audioAt * 2 * chans, blockBuffer: block!, offsetIntoDestination: 0, dataLength: n * 2 * chans)
        }
        var sb: CMSampleBuffer?
        CMAudioSampleBufferCreateReadyWithPacketDescriptions(allocator: nil, dataBuffer: block!, formatDescription: afmt!, sampleCount: n,
                                                             presentationTimeStamp: CMTime(value: CMTimeValue(audioAt), timescale: CMTimeScale(rate)),
                                                             packetDescriptions: nil, sampleBufferOut: &sb)
        aIn.append(sb!)
        audioAt += n
    }
    if audioAt >= totalSamples { aIn.markAsFinished(); done.leave() }
}
done.wait()
let sem = DispatchSemaphore(value: 0)
writer.finishWriting { sem.signal() }
sem.wait()
if writer.status != .completed { fail("fel: \(String(describing: writer.error))") }
print("\(total / step) bilder (\(String(format: "%.2f", t)) s, \(W)×\(H), \(outFPS)/s) i \(outPath)")
