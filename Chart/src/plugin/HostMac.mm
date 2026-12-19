#include <cstdio>
#include <cstdlib>
#include "Host.h"

#import <AppKit/AppKit.h>
#import <PDFKit/PDFKit.h>
#include <CoreGraphics/CoreGraphics.h>

namespace ct::host {

// Set CT_TRACE in the environment to log area events and drawing to stderr.
bool tracing() {
    static const bool on = std::getenv("CT_TRACE") != nullptr;
    return on;
}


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
        // 4D hands over either a flipped (top-left origin) or an unflipped context depending on
        // the caller (window update, FORM SCREENSHOT, printing); a negative y scale means flipped.
        CGAffineTransform ctm = CGContextGetCTM(ctx);
        if (tracing())
            std::fprintf(stderr, "CT present ctm.d=%.2f port=%.0f rect=%.0f,%.0f,%.0fx%.0f px=%dx%d\n", ctm.d,
                         target.portHeight, target.left, target.top, target.width, target.height, width, height);
        if (ctm.d < 0) {
            CGRect r = CGRectMake(target.left, target.top, target.width, target.height);
            CGContextClipToRect(ctx, r);
            CGContextTranslateCTM(ctx, 0, target.top + target.height);
            CGContextScaleCTM(ctx, 1, -1);
            CGContextDrawImage(ctx, CGRectMake(target.left, 0, target.width, target.height), image);
        } else {
            CGRect r = CGRectMake(target.left, target.portHeight - target.top - target.height, target.width, target.height);
            CGContextClipToRect(ctx, r);
            CGContextDrawImage(ctx, r, image);
        }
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

int32_t print(const PrintJob& job) {
    @autoreleasepool {
        if (job.pdf.empty() || !NSApp) return 59;
        NSData* data = [NSData dataWithBytes:job.pdf.data() length:job.pdf.size()];
        PDFDocument* document = [[PDFDocument alloc] initWithData:data];
        if (!document) return 59;
        NSPrintInfo* info = [[NSPrintInfo sharedPrintInfo] copy];
        info.horizontallyCentered = YES;
        info.verticallyCentered = NO;
        NSPrintOperation* operation = [document printOperationForPrintInfo:info
                                                               scalingMode:kPDFPrintPageScaleDownToFit
                                                                autoRotate:YES];
        if (!operation) return 59;
        operation.jobTitle = [NSString stringWithUTF8String:job.title.c_str()];
        operation.showsPrintPanel = job.dialog;
        operation.showsProgressPanel = job.cancellable;
        return [operation runOperation] ? 0 : 20;
    }
}

bool isMouseButtonDown() { return ([NSEvent pressedMouseButtons] & 1) != 0; }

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
