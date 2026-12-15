// Puts the web trailer's pictures (tools/trailer/record.mjs: 00000.jpg, 00001.jpg … at 50 a
// second) and the sound tools/trailer/trailer.c mixed for them ("webb") in one MP4.
//   swift encode_web.swift <bild-mapp> <audio.wav> <ut.mp4>
import AVFoundation
import AppKit

let args = CommandLine.arguments
guard args.count >= 4 else {
    FileHandle.standardError.write("användning: encode_web.swift <bild-mapp> <audio.wav> <ut.mp4>\n".data(using: .utf8)!)
    exit(2)
}
let dir = URL(fileURLWithPath: args[1])
let outURL = URL(fileURLWithPath: args[3])
let files = try! FileManager.default.contentsOfDirectory(atPath: dir.path).filter { $0.hasSuffix(".jpg") }.sorted()
guard let first = NSImage(contentsOf: dir.appendingPathComponent(files[0]))?.cgImage(forProposedRect: nil, context: nil, hints: nil) else { fatalError("inga bilder") }
let W = first.width, H = first.height
let fps: Int32 = 50

try? FileManager.default.removeItem(at: outURL)
let writer = try! AVAssetWriter(outputURL: outURL, fileType: .mp4)
let vIn = AVAssetWriterInput(mediaType: .video, outputSettings: [
    AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: W, AVVideoHeightKey: H,
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: 16_000_000, AVVideoMaxKeyFrameIntervalKey: Int(fps) * 2,
                                      AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel],
])
vIn.expectsMediaDataInRealTime = false
let adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: vIn, sourcePixelBufferAttributes: [
    kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA,
    kCVPixelBufferWidthKey as String: W, kCVPixelBufferHeightKey as String: H,
])
writer.add(vIn)

// the sound: 16-bit mono PCM at 44.1 kHz, cut to the film's length
let rate = 44100
let wav = try! Data(contentsOf: URL(fileURLWithPath: args[2]))
var pcm = wav.subdata(in: 44..<wav.count)
let keep = files.count * rate / Int(fps) * 2
if pcm.count > keep { pcm = pcm.prefix(keep) }
let aIn = AVAssetWriterInput(mediaType: .audio, outputSettings: [
    AVFormatIDKey: kAudioFormatMPEG4AAC, AVSampleRateKey: rate, AVNumberOfChannelsKey: 1, AVEncoderBitRateKey: 160_000,
])
aIn.expectsMediaDataInRealTime = false
writer.add(aIn)
writer.startWriting()
writer.startSession(atSourceTime: .zero)

var asbd = AudioStreamBasicDescription(mSampleRate: Float64(rate), mFormatID: kAudioFormatLinearPCM,
                                       mFormatFlags: kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked,
                                       mBytesPerPacket: 2, mFramesPerPacket: 1, mBytesPerFrame: 2, mChannelsPerFrame: 1,
                                       mBitsPerChannel: 16, mReserved: 0)
var afmt: CMAudioFormatDescription?
CMAudioFormatDescriptionCreate(allocator: nil, asbd: &asbd, layoutSize: 0, layout: nil, magicCookieSize: 0,
                               magicCookie: nil, extensions: nil, formatDescriptionOut: &afmt)
let totalSamples = pcm.count / 2
var audioAt = 0, frame = 0
let done = DispatchGroup()

done.enter()
vIn.requestMediaDataWhenReady(on: DispatchQueue(label: "video")) {
    while vIn.isReadyForMoreMediaData && frame < files.count {
        autoreleasepool {
            let img = NSImage(contentsOf: dir.appendingPathComponent(files[frame]))!.cgImage(forProposedRect: nil, context: nil, hints: nil)!
            var pb: CVPixelBuffer?
            CVPixelBufferPoolCreatePixelBuffer(nil, adaptor.pixelBufferPool!, &pb)
            CVPixelBufferLockBaseAddress(pb!, [])
            let ctx = CGContext(data: CVPixelBufferGetBaseAddress(pb!), width: W, height: H, bitsPerComponent: 8,
                                bytesPerRow: CVPixelBufferGetBytesPerRow(pb!), space: CGColorSpaceCreateDeviceRGB(),
                                bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
            ctx.draw(img, in: CGRect(x: 0, y: 0, width: W, height: H))
            CVPixelBufferUnlockBaseAddress(pb!, [])
            adaptor.append(pb!, withPresentationTime: CMTime(value: CMTimeValue(frame), timescale: fps))
        }
        frame += 1
    }
    if frame >= files.count { vIn.markAsFinished(); done.leave() }
}
done.enter()
aIn.requestMediaDataWhenReady(on: DispatchQueue(label: "audio")) {
    while aIn.isReadyForMoreMediaData && audioAt < totalSamples {
        let n = min(4096, totalSamples - audioAt)
        var block: CMBlockBuffer?
        CMBlockBufferCreateWithMemoryBlock(allocator: nil, memoryBlock: nil, blockLength: n * 2, blockAllocator: nil,
                                           customBlockSource: nil, offsetToData: 0, dataLength: n * 2, flags: 0, blockBufferOut: &block)
        pcm.withUnsafeBytes { raw in
            _ = CMBlockBufferReplaceDataBytes(with: raw.baseAddress! + audioAt * 2, blockBuffer: block!, offsetIntoDestination: 0, dataLength: n * 2)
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
if writer.status != .completed { print("fel: \(String(describing: writer.error))"); exit(1) }
print("\(files.count) bilder (\(files.count / Int(fps)) s, \(W)×\(H)) i \(outURL.path)")
