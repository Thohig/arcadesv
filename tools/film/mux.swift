// Puts a WAV under a film without encoding the picture again: the sound starts `offset`
// seconds into the film and is cut at its end.
//   mux <video.mp4> <audio.wav> <offset seconds> <out.mp4>
import AVFoundation

let a = CommandLine.arguments
guard a.count >= 5, let offset = Double(a[3]) else {
    FileHandle.standardError.write("användning: mux <film.mp4> <ljud.wav> <start i sekunder> <ut.mp4>\n".data(using: .utf8)!)
    exit(2)
}
let video = AVURLAsset(url: URL(fileURLWithPath: a[1]))
let wav = AVURLAsset(url: URL(fileURLWithPath: a[2]))
let out = URL(fileURLWithPath: a[4])
let sem = DispatchSemaphore(value: 0)

// the WAV as AAC first: a film can only carry the sound through untouched if it is
func export(_ asset: AVAsset, _ preset: String, _ url: URL, _ type: AVFileType) {
    try? FileManager.default.removeItem(at: url)
    let s = AVAssetExportSession(asset: asset, presetName: preset)!
    s.outputURL = url
    s.outputFileType = type
    s.exportAsynchronously { sem.signal() }
    sem.wait()
    if s.status != .completed { print("fel: \(String(describing: s.error))"); exit(1) }
}
let m4a = out.deletingPathExtension().appendingPathExtension("ljud.m4a")
export(wav, AVAssetExportPresetAppleM4A, m4a, .m4a)
let aac = AVURLAsset(url: m4a)

let comp = AVMutableComposition()
let vSrc = video.tracks(withMediaType: .video)[0]
let length = video.duration
let vt = comp.addMutableTrack(withMediaType: .video, preferredTrackID: kCMPersistentTrackID_Invalid)!
try! vt.insertTimeRange(CMTimeRange(start: .zero, duration: length), of: vSrc, at: .zero)
let at = CMTime(seconds: offset, preferredTimescale: 44100)
let aSrc = aac.tracks(withMediaType: .audio)[0]
let room = CMTimeSubtract(length, at)
let aLen = CMTimeMinimum(aac.duration, room)
if aLen > .zero {
    let atr = comp.addMutableTrack(withMediaType: .audio, preferredTrackID: kCMPersistentTrackID_Invalid)!
    try! atr.insertTimeRange(CMTimeRange(start: .zero, duration: aLen), of: aSrc, at: at)
}
export(comp, AVAssetExportPresetPassthrough, out, .mp4)
try? FileManager.default.removeItem(at: m4a)
print("\(out.path): \(Int(length.seconds)) s, ljudet från \(offset) s")
