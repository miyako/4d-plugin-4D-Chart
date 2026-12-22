#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cstdlib>
#include "Host.h"
#include "ui/Editor.h"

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

namespace {

// 4D's Get current printer reports the CUPS queue name (HP_OfficeJet_Pro_9010_series), AppKit
// names printers by display name (HP OfficeJet Pro 9010 series): try the name as given, then map
// the queue name through Print Core.
NSPrinter* printerNamed(const std::string& name) {
    if (name.empty()) return nil;
    NSString* given = [NSString stringWithUTF8String:name.c_str()];
    if (!given) return nil;
    if (NSPrinter* printer = [NSPrinter printerWithName:given]) return printer;
    PMPrinter queue = PMPrinterCreateFromPrinterID((__bridge CFStringRef)given);
    if (!queue) return nil;
    NSString* display = (__bridge NSString*)PMPrinterGetName(queue);
    NSPrinter* printer = display ? [NSPrinter printerWithName:display] : nil;
    PMRelease(queue);
    return printer;
}

}  // namespace

int32_t print(const PrintJob& job) {
    @autoreleasepool {
        if (job.pdf.empty() || !NSApp) return 59;
        NSData* data = [NSData dataWithBytes:job.pdf.data() length:job.pdf.size()];
        PDFDocument* document = [[PDFDocument alloc] initWithData:data];
        if (!document) return 59;
        NSPrintInfo* info = [[NSPrintInfo sharedPrintInfo] copy];
        info.horizontallyCentered = YES;
        info.verticallyCentered = YES;
        // Without Page Setup the paper takes the document's orientation. (PDFKit's auto-rotation
        // placed a landscape page partly off portrait paper, clipping its left and bottom.)
        info.orientation = job.pageWidth > job.pageHeight ? NSPaperOrientationLandscape : NSPaperOrientationPortrait;
        if (job.paper) {
            // Each PDF page is the whole sheet (margins included), as chosen in Page Setup.
            info.orientation = job.orientation == 2 ? NSPaperOrientationLandscape : NSPaperOrientationPortrait;
            info.paperSize = NSMakeSize(job.pageWidth, job.pageHeight);
            info.leftMargin = info.rightMargin = info.topMargin = info.bottomMargin = 0;
            info.verticallyCentered = YES;
        }
        // 4D's print settings: its current printer, and its "file" destination (2), which saves the
        // job to that path without a print dialog, as on Windows. (The "PDF file" destination, 3,
        // is written directly by the caller.)
        NSPrinter* printer = printerNamed(job.printer);
        if (printer) info.printer = printer;
        if (tracing())
            std::fprintf(stderr, "CT print mainThread=%d printer '%s' -> '%s' file '%s'\n", int([NSThread isMainThread]), job.printer.c_str(),
                         printer ? printer.name.UTF8String : "(default)", job.outputPath.c_str());
        bool toFile = !job.outputPath.empty();
        if (toFile) {
            NSString* path = [NSString stringWithUTF8String:job.outputPath.c_str()];
            if (!path) return 59;
            info.jobDisposition = NSPrintSaveJob;
            info.dictionary[NSPrintJobSavingURL] = [NSURL fileURLWithPath:path];
        }
        NSPrintOperation* operation = [document printOperationForPrintInfo:info
                                                               scalingMode:kPDFPrintPageScaleDownToFit
                                                                autoRotate:NO];
        if (!operation) return 59;
        NSString* title = [NSString stringWithUTF8String:job.title.c_str()];
        if (title) operation.jobTitle = title;
        operation.showsPrintPanel = job.dialog && !toFile;
        operation.showsProgressPanel = job.cancellable;
        return [operation runOperation] ? 0 : 20;
    }
}

}  // namespace ct::host

// --- Native text input --------------------------------------------------------------------------
// While a text object is edited, a 1x1 view in the area's window becomes first responder and
// routes keys through -interpretKeyEvents:, so the input method (IME) sees them. It never takes
// mouse events (hitTest returns nil), so clicks still reach 4D. Teardown can run from 4D's own
// process context (for instance closing the form), where HIToolbox must not be called: the view
// only gives up first responder and the input context deactivates by itself.

@interface CTTextInputView : NSView <NSTextInputClient> {
@public
    ct::host::TextInputClient* client;
    ct::host::AreaFrame area;
    NSResponder* previous;  // not retained: 4D's own responder, restored when input ends
    NSView* target;         // not retained: 4D's view under the area, redisplayed after input
    NSString* marked;
}
@end

namespace {
CTTextInputView* gInputView = nil;

std::string toUTF8(id string) {
    NSString* s = [string isKindOfClass:[NSAttributedString class]] ? [(NSAttributedString*)string string] : (NSString*)string;
    const char* c = s ? [s UTF8String] : nullptr;
    return c ? std::string(c) : std::string();
}

uint32_t modifiersOf(NSEventModifierFlags f) {
    uint32_t m = 0;
    if (f & NSEventModifierFlagShift) m |= ct::ui::kShift;
    if (f & NSEventModifierFlagControl) m |= ct::ui::kControl;
    if (f & NSEventModifierFlagOption) m |= ct::ui::kAlt;
    if (f & NSEventModifierFlagCommand) m |= ct::ui::kCommand;
    return m;
}
}  // namespace

@implementation CTTextInputView

- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)point { return nil; }

- (BOOL)resignFirstResponder {
    // Focus moved elsewhere (for instance a click in another 4D field): stop editing the text.
    // The responder chain is already changing, so detach without touching it and remove the view
    // once the current event is done.
    if (client && gInputView == self) {
        ct::host::TextInputClient* c = client;
        gInputView = nil;
        client = nullptr;
        c->focusLost();
        if (target) [target setNeedsDisplay:YES];
        CTTextInputView* me = self;
        dispatch_async(dispatch_get_main_queue(), ^{
            [me removeFromSuperview];
            [me release];
        });
        if (ct::host::tracing()) std::fprintf(stderr, "CT text input lost focus\n");
    }
    return YES;
}

- (void)dealloc {
    [marked release];
    [super dealloc];
}

- (void)changed {
    if (target) [target setNeedsDisplay:YES];
    if (client && !client->editing()) ct::host::endTextInput(client);
}

- (void)keyDown:(NSEvent*)event {
    if (!client) return;
    if (event.modifierFlags & NSEventModifierFlagCommand) {
        if (previous) [previous keyDown:event];
        return;
    }
    if (ct::host::tracing()) std::fprintf(stderr, "CT text input key '%s'\n", event.characters.UTF8String ?: "");
    [self interpretKeyEvents:@[ event ]];
    [self changed];
}

- (void)insertText:(id)string replacementRange:(NSRange)range {
    if (!client) return;
    [marked release];
    marked = nil;
    client->insertText(toUTF8(string));
    [self changed];
}

- (void)setMarkedText:(id)string selectedRange:(NSRange)selected replacementRange:(NSRange)range {
    if (!client) return;
    NSString* s = [string isKindOfClass:[NSAttributedString class]] ? [(NSAttributedString*)string string] : (NSString*)string;
    [marked release];
    marked = s.length ? [s copy] : nil;
    // The selection is in UTF-16 units; the editor counts code points.
    NSUInteger units = std::min<NSUInteger>(selected.location, s.length);
    std::string before = toUTF8([s substringToIndex:units]);
    int32_t caret = 0;
    for (unsigned char c : before)
        if ((c & 0xC0) != 0x80) ++caret;
    client->setMarkedText(toUTF8(s), caret);
    [self changed];
}

- (void)unmarkText {
    if (!client || !marked) return;
    std::string text = toUTF8(marked);
    [marked release];
    marked = nil;
    client->insertText(text);
    [self changed];
}

- (BOOL)hasMarkedText { return marked.length > 0; }
- (NSRange)markedRange { return marked.length ? NSMakeRange(0, marked.length) : NSMakeRange(NSNotFound, 0); }
- (NSRange)selectedRange { return NSMakeRange(marked.length, 0); }
- (NSArray<NSAttributedStringKey>*)validAttributesForMarkedText { return @[]; }
- (NSAttributedString*)attributedSubstringForProposedRange:(NSRange)range actualRange:(NSRangePointer)actual { return nil; }
- (NSUInteger)characterIndexForPoint:(NSPoint)point { return NSNotFound; }

- (NSRect)firstRectForCharacterRange:(NSRange)range actualRange:(NSRangePointer)actual {
    double x = 0, y = 0, w = 1, h = 16;
    if (!client || !client->caretRect(x, y, w, h) || !self.superview || !self.window) return NSZeroRect;
    NSView* host = self.superview;
    NSRect r = NSMakeRect(area.left + x, area.top + y, w, h);
    if (!host.isFlipped) r.origin.y = host.bounds.size.height - (area.top + y + h);
    return [self.window convertRectToScreen:[host convertRect:r toView:nil]];
}

- (void)doCommandBySelector:(SEL)selector {
    if (!client) return;
    using ct::ui::Key;
    struct Map { const char* name; Key key; uint32_t mods; };
    static const Map map[] = {
        {"deleteBackward:", Key::Backspace, 0}, {"deleteForward:", Key::Delete, 0},
        {"moveLeft:", Key::Left, 0}, {"moveRight:", Key::Right, 0}, {"moveUp:", Key::Up, 0}, {"moveDown:", Key::Down, 0},
        {"moveLeftAndModifySelection:", Key::Left, ct::ui::kShift}, {"moveRightAndModifySelection:", Key::Right, ct::ui::kShift},
        {"moveUpAndModifySelection:", Key::Up, ct::ui::kShift}, {"moveDownAndModifySelection:", Key::Down, ct::ui::kShift},
        {"moveToBeginningOfLine:", Key::Home, 0}, {"moveToLeftEndOfLine:", Key::Home, 0},
        {"moveToEndOfLine:", Key::End, 0}, {"moveToRightEndOfLine:", Key::End, 0},
        {"insertNewline:", Key::Enter, 0}, {"insertLineBreak:", Key::Enter, 0}, {"insertTab:", Key::Tab, 0},
        {"insertBacktab:", Key::Tab, ct::ui::kShift}, {"cancelOperation:", Key::Escape, 0},
    };
    const char* name = sel_getName(selector);
    for (const auto& m : map) {
        if (std::strcmp(name, m.name) == 0) {
            client->key(int(m.key), m.mods | modifiersOf(NSApp.currentEvent.modifierFlags & NSEventModifierFlagShift));
            return;
        }
    }
}

@end

namespace ct::host {

namespace {
// CT_IME_SELFTEST=1: exercise the input path the way the system does. Real key events go through
// NSApp (window, first responder, -interpretKeyEvents:), then the NSTextInputClient calls an input
// method makes: a composition, then its commit. Used by the form_test_ime check.
void selfTest(CTTextInputView* view) {
    [view retain];
    auto after = [](double seconds, void (^block)(void)) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, int64_t(seconds * NSEC_PER_SEC)), dispatch_get_main_queue(), block);
    };
    after(0.15, ^{
        NSWindow* window = view.window;
        for (NSString* c in @[ @"a", @"b" ]) {
            for (NSEventType type : {NSEventTypeKeyDown, NSEventTypeKeyUp}) {
                NSEvent* e = [NSEvent keyEventWithType:type location:NSZeroPoint modifierFlags:0 timestamp:0
                                          windowNumber:window.windowNumber context:nil characters:c
                           charactersIgnoringModifiers:c isARepeat:NO keyCode:c.UTF8String[0] == 'a' ? 0 : 11];
                [NSApp postEvent:e atStart:NO];
            }
        }
    });
    after(0.40, ^{
        if (view->client) [view setMarkedText:@"にほん" selectedRange:NSMakeRange(3, 0) replacementRange:NSMakeRange(NSNotFound, 0)];
        if (tracing()) std::fprintf(stderr, "CT selftest marked\n");
    });
    after(1.00, ^{
        NSRect r = [view firstRectForCharacterRange:NSMakeRange(0, 0) actualRange:nullptr];
        if (tracing()) std::fprintf(stderr, "CT selftest caret screen=%.0f,%.0f %.0fx%.0f\n", r.origin.x, r.origin.y, r.size.width, r.size.height);
        if (view->client) [view insertText:@"日本" replacementRange:NSMakeRange(NSNotFound, 0)];
        if (tracing()) std::fprintf(stderr, "CT selftest committed\n");
        [view release];
    });
}
}  // namespace

bool beginTextInput(TextInputClient* client, const AreaFrame& frame) {
    @autoreleasepool {
        if (gInputView && gInputView->client == client) {
            gInputView->area = frame;
            return true;
        }
        if (gInputView) endTextInput(gInputView->client);
        NSWindow* window = NSApp.keyWindow;
        NSView* content = window.contentView;
        if (!window || !content) return false;
        NSPoint inside = NSMakePoint(frame.left + 1, frame.top + 1);
        if (!content.isFlipped) inside.y = content.bounds.size.height - inside.y;
        CTTextInputView* view = [[CTTextInputView alloc] initWithFrame:NSMakeRect(0, 0, 1, 1)];
        view->client = client;
        view->area = frame;
        view->previous = window.firstResponder;
        view->target = [content hitTest:[content convertPoint:inside toView:content.superview]];
        if (!view->target) view->target = content;
        [content addSubview:view];
        gInputView = view;  // set first: making it first responder may already send area events
        if (![window makeFirstResponder:view]) {
            gInputView = nil;
            [view removeFromSuperview];
            [view release];
            return false;
        }
        if (tracing()) std::fprintf(stderr, "CT text input begin\n");
        if (std::getenv("CT_IME_SELFTEST")) selfTest(view);
        return true;
    }
}

void endTextInput(TextInputClient* client) {
    @autoreleasepool {
        CTTextInputView* view = gInputView;
        if (!view || view->client != client) return;
        gInputView = nil;
        view->client = nullptr;
        NSWindow* window = view.window;
        if (window && window.firstResponder == view) {
            NSResponder* previous = view->previous;
            BOOL restored = NO;
            if ([previous isKindOfClass:[NSView class]] && [(NSView*)previous window] == window)
                restored = [window makeFirstResponder:previous];
            if (!restored) [window makeFirstResponder:nil];
        }
        if (view->target) [view->target setNeedsDisplay:YES];
        [view removeFromSuperview];
        [view release];
        if (tracing()) std::fprintf(stderr, "CT text input end\n");
    }
}

bool textInputActive(const TextInputClient* client) { return gInputView && gInputView->client == client; }
bool textInputOwnsFocus(const TextInputClient* client) { return textInputActive(client); }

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
