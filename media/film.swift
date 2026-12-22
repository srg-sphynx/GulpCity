// film.swift <raw 240x432 RGB> <out.mp4> <out.gif>: 30 fps H.264 at twice the size, and a 15 fps GIF.
import AVFoundation
import ImageIO
import UniformTypeIdentifiers
let raw = try Data(contentsOf: URL(fileURLWithPath: CommandLine.arguments[1])), w = 240, h = 432, size = w * h * 3, count = raw.count / size
try? FileManager.default.removeItem(atPath: CommandLine.arguments[2])       // the writer refuses to replace a file
let writer = try AVAssetWriter(outputURL: URL(fileURLWithPath: CommandLine.arguments[2]), fileType: .mp4)
let input = AVAssetWriterInput(mediaType: .video, outputSettings: [AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: w * 2, AVVideoHeightKey: h * 2,
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: 1_600_000, AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel]])
let adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: input, sourcePixelBufferAttributes: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA, kCVPixelBufferWidthKey as String: w * 2, kCVPixelBufferHeightKey as String: h * 2])
writer.shouldOptimizeForNetworkUse = true; writer.add(input); writer.startWriting(); writer.startSession(atSourceTime: .zero)
raw.withUnsafeBytes { (p: UnsafeRawBufferPointer) in
    for f in 0..<count {
        while !input.isReadyForMoreMediaData { usleep(1000) }
        var b: CVPixelBuffer?; CVPixelBufferPoolCreatePixelBuffer(nil, adaptor.pixelBufferPool!, &b); CVPixelBufferLockBaseAddress(b!, [])
        let d = CVPixelBufferGetBaseAddress(b!)!.assumingMemoryBound(to: UInt8.self), row = CVPixelBufferGetBytesPerRow(b!)
        for y in 0..<h * 2 { for x in 0..<w * 2 { let s = f * size + ((y / 2) * w + x / 2) * 3, o = y * row + x * 4; d[o] = p[s + 2]; d[o + 1] = p[s + 1]; d[o + 2] = p[s]; d[o + 3] = 255 } }
        CVPixelBufferUnlockBaseAddress(b!, []); adaptor.append(b!, withPresentationTime: CMTime(value: CMTimeValue(f), timescale: 30))
    }
}
input.markAsFinished(); let done = DispatchSemaphore(value: 0); writer.finishWriting { done.signal() }; done.wait()
let keep = (0..<count).filter { $0 % 2 == 0 && ($0 % 75) >= 15 && ($0 % 75) < 60 }
let gif = CGImageDestinationCreateWithURL(URL(fileURLWithPath: CommandLine.arguments[3]) as CFURL, UTType.gif.identifier as CFString, keep.count, nil)!
CGImageDestinationSetProperties(gif, [kCGImagePropertyGIFDictionary: [kCGImagePropertyGIFLoopCount: 0]] as CFDictionary)
for f in keep {
    let img = CGImage(width: w, height: h, bitsPerComponent: 8, bitsPerPixel: 24, bytesPerRow: w * 3, space: CGColorSpace(name: CGColorSpace.sRGB)!, bitmapInfo: [], provider: CGDataProvider(data: raw.subdata(in: f * size..<(f + 1) * size) as CFData)!, decode: nil, shouldInterpolate: false, intent: .defaultIntent)!
    CGImageDestinationAddImage(gif, img, [kCGImagePropertyGIFDictionary: [kCGImagePropertyGIFDelayTime: 0.067]] as CFDictionary)
}
print("video:", writer.status == .completed, "frames:", count, "gif:", CGImageDestinationFinalize(gif), keep.count)
