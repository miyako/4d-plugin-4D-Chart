#include "Host.h"

#import <AppKit/AppKit.h>
#include <CoreGraphics/CoreGraphics.h>

namespace ct::host {

double backingScale(const DrawTarget& target) {
    if (!target.context) return 1.0;
    CGSize s = CGContextConvertSizeToDeviceSpace(static_cast<CGContextRef>(target.context), CGSizeMake(1, 1));
    double scale = std::fabs(s.width);
    return (scale >= 1.0 && scale <= 4.0) ? scale : 1.0;
}

void present(const DrawTarget& target, const void* pixels, int width, int height, size_t rowBytes) {
    CGContextRef ctx = static_cast<CGContextRef>(target.context);
    if (!ctx || width <= 0 || height <= 0) return;
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGDataProviderRef provider = CGDataProviderCreateWithData(nullptr, pixels, rowBytes * size_t(height), nullptr);
    CGImageRef image = CGImageCreate(size_t(width), size_t(height), 8, 32, rowBytes, space,
                                     CGBitmapInfo(kCGBitmapByteOrder32Little) | CGBitmapInfo(kCGImageAlphaPremultipliedFirst), provider, nullptr,
                                     false, kCGRenderingIntentDefault);
    if (image) {
        CGContextSaveGState(ctx);
        CGContextSetInterpolationQuality(ctx, kCGInterpolationNone);
        // The 4D port is not flipped: convert the top-left area rectangle.
        CGRect r = CGRectMake(target.left, target.portHeight - target.top - target.height, target.width, target.height);
        CGContextClipToRect(ctx, r);
        CGContextDrawImage(ctx, r, image);
        CGContextRestoreGState(ctx);
        CGImageRelease(image);
    }
    CGDataProviderRelease(provider);
    CGColorSpaceRelease(space);
}

bool isDarkMode() {
    @autoreleasepool {
        if (@available(macOS 10.14, *)) {
            NSAppearance* appearance = NSApp ? NSApp.effectiveAppearance : NSAppearance.currentDrawingAppearance;
            NSAppearanceName best = [appearance bestMatchFromAppearancesWithNames:@[ NSAppearanceNameAqua, NSAppearanceNameDarkAqua ]];
            return [best isEqualToString:NSAppearanceNameDarkAqua];
        }
        return false;
    }
}

bool readClipboardPicture(std::vector<uint8_t>& out) {
    @autoreleasepool {
        NSPasteboard* pb = [NSPasteboard generalPasteboard];
        NSData* data = [pb dataForType:NSPasteboardTypePNG];
        if (!data) {
            NSImage* image = [[NSImage alloc] initWithPasteboard:pb];
            if (!image) return false;
            CGImageRef cg = [image CGImageForProposedRect:nullptr context:nil hints:nil];
            if (!cg) return false;
            NSBitmapImageRep* rep = [[NSBitmapImageRep alloc] initWithCGImage:cg];
            data = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        }
        if (!data || data.length == 0) return false;
        const uint8_t* bytes = static_cast<const uint8_t*>(data.bytes);
        out.assign(bytes, bytes + data.length);
        return true;
    }
}

bool writeClipboardPicture(const std::vector<uint8_t>& png) {
    @autoreleasepool {
        NSPasteboard* pb = [NSPasteboard generalPasteboard];
        [pb clearContents];
        NSData* data = [NSData dataWithBytes:png.data() length:png.size()];
        return [pb setData:data forType:NSPasteboardTypePNG];
    }
}

}  // namespace ct::host

namespace ct::host {

std::string nativePath(const std::string& path) {
    if (path.empty() || path[0] == '/') return path;
    if (path.find(':') == std::string::npos) return path;
    @autoreleasepool {
        CFStringRef s = CFStringCreateWithBytes(nullptr, reinterpret_cast<const UInt8*>(path.data()), CFIndex(path.size()),
                                                kCFStringEncodingUTF8, false);
        if (!s) return path;
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
        CFURLRef url = CFURLCreateWithFileSystemPath(nullptr, s, kCFURLHFSPathStyle, path.back() == ':');
#pragma clang diagnostic pop
        CFRelease(s);
        if (!url) return path;
        char buffer[4096];
        std::string out = path;
        if (CFURLGetFileSystemRepresentation(url, true, reinterpret_cast<UInt8*>(buffer), sizeof buffer)) out = buffer;
        CFRelease(url);
        return out;
    }
}

}  // namespace ct::host
