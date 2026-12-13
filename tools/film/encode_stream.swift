// Makes a film from pictures that come on stdin, so a long film needs no folder of pictures:
// each picture is a 4-byte little-endian length and a JPEG or PNG. Video only; tools/film/mux.swift
// puts the sound with it.
//   encode_stream <out.mp4> <fps> [hevc|h264] [Mbit/s] [scale] [nearest]
// scale: the pictures are drawn that many times larger (the Mac's 640 x 480 pixels), with
// nearest: sharp pixels.
import AVFoundation
import CoreGraphics
import ImageIO

let args = CommandLine.arguments
guard args.count >= 3, let fps = Int32(args[2]) else {
    FileHandle.standardError.write("användning: encode_stream <ut.mp4> <fps> [hevc|h264] [Mbit/s] [skala] [nearest]\n".data(using: .utf8)!)
    exit(2)
}
let outURL = URL(fileURLWithPath: args[1])
let hevc = args.count <= 3 || args[3] != "h264"
let mbit = args.count > 4 ? Int(args[4]) ?? 12 : 12
let scale = args.count > 5 ? Int(args[5]) ?? 1 : 1
let nearest = args.count > 6 && args[6] == "nearest"

let input = FileHandle.standardInput
func readExactly(_ n: Int) -> Data? {
    var d = Data()
    while d.count < n {
        let part = input.readData(ofLength: n - d.count)
        if part.isEmpty { return nil }
        d.append(part)
    }
    return d
}
func nextImage() -> CGImage? {
    guard let h = readExactly(4) else { return nil }
    let n = Int(h[0]) | Int(h[1]) << 8 | Int(h[2]) << 16 | Int(h[3]) << 24
    guard n > 0, let d = readExactly(n), let src = CGImageSourceCreateWithData(d as CFData, nil) else { return nil }
    return CGImageSourceCreateImageAtIndex(src, 0, nil)
}

guard let first = nextImage() else { fatalError("ingen bild") }
let W = first.width * scale, H = first.height * scale
try? FileManager.default.removeItem(at: outURL)
let writer = try! AVAssetWriter(outputURL: outURL, fileType: .mp4)
let vIn = AVAssetWriterInput(mediaType: .video, outputSettings: [
    AVVideoCodecKey: hevc ? AVVideoCodecType.hevc : AVVideoCodecType.h264, AVVideoWidthKey: W, AVVideoHeightKey: H,
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: mbit * 1_000_000, AVVideoMaxKeyFrameIntervalKey: Int(fps) * 2],
])
vIn.expectsMediaDataInRealTime = false
let adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: vIn, sourcePixelBufferAttributes: [
    kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA,
    kCVPixelBufferWidthKey as String: W, kCVPixelBufferHeightKey as String: H,
])
writer.add(vIn)
writer.startWriting()
writer.startSession(atSourceTime: .zero)

var frame: Int64 = 0
var img: CGImage? = first
while let im = img {
    autoreleasepool {
        while !vIn.isReadyForMoreMediaData { usleep(2000) }
        var pb: CVPixelBuffer?
        CVPixelBufferPoolCreatePixelBuffer(nil, adaptor.pixelBufferPool!, &pb)
        CVPixelBufferLockBaseAddress(pb!, [])
        let ctx = CGContext(data: CVPixelBufferGetBaseAddress(pb!), width: W, height: H, bitsPerComponent: 8,
                            bytesPerRow: CVPixelBufferGetBytesPerRow(pb!), space: CGColorSpaceCreateDeviceRGB(),
                            bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
        ctx.interpolationQuality = nearest ? .none : .high
        ctx.draw(im, in: CGRect(x: 0, y: 0, width: W, height: H))
        CVPixelBufferUnlockBaseAddress(pb!, [])
        adaptor.append(pb!, withPresentationTime: CMTime(value: frame, timescale: fps))
        frame += 1
    }
    img = nextImage()
}
vIn.markAsFinished()
let sem = DispatchSemaphore(value: 0)
writer.finishWriting { sem.signal() }
sem.wait()
if writer.status != .completed { print("fel: \(String(describing: writer.error))"); exit(1) }
print("\(frame) bilder (\(frame / Int64(fps)) s, \(W)×\(H)) i \(outURL.path)")
