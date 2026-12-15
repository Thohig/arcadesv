// One picture of a film, in full size, as PNG: the backdrops of the third trailer's Blender
// scenes ("Papperteatern", tools/trailer/make_papperteatern.sh) are pictures of its game shots.
//   stillbild <film.mp4> <seconds> <out.png>
import AVFoundation
import AppKit

let a = CommandLine.arguments
guard a.count == 4, let secs = Double(a[2]) else {
    FileHandle.standardError.write("användning: stillbild <film.mp4> <sekunder> <ut.png>\n".data(using: .utf8)!)
    exit(2)
}
let gen = AVAssetImageGenerator(asset: AVURLAsset(url: URL(fileURLWithPath: a[1])))
gen.requestedTimeToleranceBefore = .zero
gen.requestedTimeToleranceAfter = .zero
do {
    let img = try gen.copyCGImage(at: CMTime(seconds: secs, preferredTimescale: 600), actualTime: nil)
    try NSBitmapImageRep(cgImage: img).representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: a[3]))
} catch {
    FileHandle.standardError.write("\(a[1]): \(error)\n".data(using: .utf8)!)
    exit(1)
}
