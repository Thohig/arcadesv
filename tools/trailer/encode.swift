// Turns what msnt_trailer wrote (frames.bin and audio.wav) into an MP4: H.264 video at the
// game's 25 frames per second, doubled to 1280 x 960 with sharp pixels, and AAC sound.
// Uses only AVFoundation, which every Mac has, so no ffmpeg is needed.
//
// Usage: swift tools/trailer/encode.swift <folder> <out.mp4> [first-frame count]
//   (count: only the first that many frames, for the short version)
import AVFoundation
import CoreVideo
import Foundation

let args = CommandLine.arguments
guard args.count >= 3 else {
    FileHandle.standardError.write("användning: encode.swift <mapp> <ut.mp4> [antal bilder]\n".data(using: .utf8)!)
    exit(2)
}
let dir = URL(fileURLWithPath: args[1])
let outURL = URL(fileURLWithPath: args[2])
let video = try! Data(contentsOf: dir.appendingPathComponent("frames.bin"), options: .alwaysMapped)

func u32(_ at: Int) -> Int {
    return Int(video[at]) | Int(video[at + 1]) << 8 | Int(video[at + 2]) << 16 | Int(video[at + 3]) << 24
}
guard video.prefix(8) == "MSNTVID1".data(using: .ascii)! else { fatalError("inte en trailerfil") }
let w = u32(8), h = u32(12), fps = u32(16)
var count = u32(20)
if args.count > 3, let n = Int(args[3]) { count = min(count, n) }
let scale = 2
let ow = w * scale, oh = h * scale
let frameBytes = 768 + w * h

try? FileManager.default.removeItem(at: outURL)
let writer = try! AVAssetWriter(outputURL: outURL, fileType: .mp4)
let vIn = AVAssetWriterInput(mediaType: .video, outputSettings: [
    AVVideoCodecKey: AVVideoCodecType.h264,
    AVVideoWidthKey: ow,
    AVVideoHeightKey: oh,
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: 8_000_000, AVVideoMaxKeyFrameIntervalKey: fps * 2],
])
vIn.expectsMediaDataInRealTime = false
let adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: vIn, sourcePixelBufferAttributes: [
    kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA,
    kCVPixelBufferWidthKey as String: ow,
    kCVPixelBufferHeightKey as String: oh,
])
writer.add(vIn)

// the sound: the WAV's 16-bit samples, cut to the frames kept
let wav = try! Data(contentsOf: dir.appendingPathComponent("audio.wav"))
let rate = 44100
var pcm = wav.subdata(in: 44..<wav.count)
let keepBytes = count * rate / fps * 2
if pcm.count > keepBytes { pcm = pcm.prefix(keepBytes) }
let aIn = AVAssetWriterInput(mediaType: .audio, outputSettings: [
    AVFormatIDKey: kAudioFormatMPEG4AAC,
    AVSampleRateKey: rate,
    AVNumberOfChannelsKey: 1,
    AVEncoderBitRateKey: 128_000,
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

func audioBuffer(from: Int, samples: Int) -> CMSampleBuffer {
    var block: CMBlockBuffer?
    let bytes = samples * 2
    CMBlockBufferCreateWithMemoryBlock(allocator: nil, memoryBlock: nil, blockLength: bytes, blockAllocator: nil,
                                       customBlockSource: nil, offsetToData: 0, dataLength: bytes, flags: 0,
                                       blockBufferOut: &block)
    pcm.withUnsafeBytes { raw in
        _ = CMBlockBufferReplaceDataBytes(with: raw.baseAddress! + from * 2, blockBuffer: block!, offsetIntoDestination: 0,
                                          dataLength: bytes)
    }
    var sb: CMSampleBuffer?
    CMAudioSampleBufferCreateReadyWithPacketDescriptions(allocator: nil, dataBuffer: block!, formatDescription: afmt!,
                                                         sampleCount: samples,
                                                         presentationTimeStamp: CMTime(value: CMTimeValue(from), timescale: CMTimeScale(rate)),
                                                         packetDescriptions: nil, sampleBufferOut: &sb)
    return sb!
}

let totalSamples = pcm.count / 2
var audioAt = 0
var frame = 0
let queue = DispatchQueue(label: "encode")
let done = DispatchGroup()

done.enter()
vIn.requestMediaDataWhenReady(on: queue) {
    while vIn.isReadyForMoreMediaData && frame < count {
        var pb: CVPixelBuffer?
        CVPixelBufferPoolCreatePixelBuffer(nil, adaptor.pixelBufferPool!, &pb)
        let buf = pb!
        CVPixelBufferLockBaseAddress(buf, [])
        let dst = CVPixelBufferGetBaseAddress(buf)!.assumingMemoryBound(to: UInt8.self)
        let pitch = CVPixelBufferGetBytesPerRow(buf)
        let base = 24 + frame * frameBytes
        video.withUnsafeBytes { (raw: UnsafeRawBufferPointer) in
            let src = raw.baseAddress!.assumingMemoryBound(to: UInt8.self) + base
            let pal = src, px = src + 768
            for y in 0..<h {
                let row0 = dst + (y * scale) * pitch
                for x in 0..<w {
                    let c = Int(px[y * w + x]) * 3
                    let o = x * scale * 4
                    for d in 0..<scale {
                        row0[o + d * 4] = pal[c + 2]
                        row0[o + d * 4 + 1] = pal[c + 1]
                        row0[o + d * 4 + 2] = pal[c]
                        row0[o + d * 4 + 3] = 255
                    }
                }
                for d in 1..<scale { memcpy(row0 + d * pitch, row0, ow * 4) }
            }
        }
        CVPixelBufferUnlockBaseAddress(buf, [])
        adaptor.append(buf, withPresentationTime: CMTime(value: CMTimeValue(frame), timescale: CMTimeScale(fps)))
        frame += 1
    }
    if frame >= count {
        vIn.markAsFinished()
        done.leave()
    }
}

done.enter()
aIn.requestMediaDataWhenReady(on: DispatchQueue(label: "audio")) {
    while aIn.isReadyForMoreMediaData && audioAt < totalSamples {
        let n = min(4096, totalSamples - audioAt)
        aIn.append(audioBuffer(from: audioAt, samples: n))
        audioAt += n
    }
    if audioAt >= totalSamples {
        aIn.markAsFinished()
        done.leave()
    }
}

done.wait()
let sem = DispatchSemaphore(value: 0)
writer.finishWriting { sem.signal() }
sem.wait()
if writer.status != .completed {
    print("fel: \(String(describing: writer.error))")
    exit(1)
}
print("\(count) bilder (\(count / fps) s) i \(outURL.path)")
