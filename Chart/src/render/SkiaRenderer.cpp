#include "SkiaRenderer.h"

#include "../core/Color.h"
#include "../core/Json.h"

#include "include/codec/SkCodec.h"
#include "include/codec/SkJpegDecoder.h"
#include "include/codec/SkPngDecoder.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkData.h"
#include "include/core/SkDataTable.h"
#include "include/core/SkFont.h"
#include "include/core/SkFontMetrics.h"
#include "include/core/SkFontMgr.h"
#include "include/core/SkImage.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPath.h"
#include "include/core/SkPathBuilder.h"
#include "include/core/SkPathEffect.h"
#include "include/core/SkRRect.h"
#include "include/core/SkShader.h"
#include "include/core/SkStream.h"
#include "include/core/SkSurface.h"
#include "include/core/SkTypeface.h"
#include "include/docs/SkPDFDocument.h"
#include "include/effects/SkDashPathEffect.h"
#include "include/effects/SkGradientShader.h"
#include "include/encode/SkJpegEncoder.h"
#include "include/encode/SkPngEncoder.h"
#include "include/svg/SkSVGCanvas.h"

#if defined(__APPLE__)
#include "include/ports/SkFontMgr_mac_ct.h"
#elif defined(_WIN32)
#include "include/ports/SkTypeface_win.h"
#endif

#include <cmath>
#include <cstring>
#include <map>
#include <mutex>

namespace ct {

namespace {

constexpr const char* kEmbedKey = "com.4d.chart";

sk_sp<SkFontMgr> fontManager() {
    static sk_sp<SkFontMgr> mgr = [] {
#if defined(__APPLE__)
        return SkFontMgr_New_CoreText(nullptr);
#elif defined(_WIN32)
        return SkFontMgr_New_DirectWrite();
#else
        return SkFontMgr::RefEmpty();
#endif
    }();
    return mgr;
}

std::mutex& typefaceMutex() {
    static std::mutex m;
    return m;
}

const char* defaultFamily() {
#if defined(__APPLE__)
    return "Helvetica Neue";
#elif defined(_WIN32)
    return "Segoe UI";
#else
    return "sans-serif";
#endif
}

sk_sp<SkTypeface> typefaceFor(const TextStyle& style) {
    std::lock_guard<std::mutex> lock(typefaceMutex());
    static std::map<std::pair<int32_t, int32_t>, sk_sp<SkTypeface>> cache;
    auto key = std::make_pair(style.font, style.style & (kStyleBold | kStyleItalic));
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
    std::string family = FontTable::shared().name(style.font);
    if (family.empty()) family = defaultFamily();
    SkFontStyle fs((style.style & kStyleBold) ? SkFontStyle::kBold_Weight : SkFontStyle::kNormal_Weight,
                   SkFontStyle::kNormal_Width,
                   (style.style & kStyleItalic) ? SkFontStyle::kItalic_Slant : SkFontStyle::kUpright_Slant);
    sk_sp<SkFontMgr> mgr = fontManager();
    sk_sp<SkTypeface> tf = mgr->matchFamilyStyle(family.c_str(), fs);
    if (!tf) tf = mgr->matchFamilyStyle(defaultFamily(), fs);
    if (!tf) tf = mgr->legacyMakeTypeface(nullptr, fs);
    cache[key] = tf;
    return tf;
}

sk_sp<SkTypeface> fallbackFor(const sk_sp<SkTypeface>& base, SkUnichar ch, const TextStyle& style) {
    std::lock_guard<std::mutex> lock(typefaceMutex());
    static std::map<std::pair<SkUnichar, int32_t>, sk_sp<SkTypeface>> cache;
    auto key = std::make_pair(ch, style.style & (kStyleBold | kStyleItalic));
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
    SkFontStyle fs = base ? base->fontStyle() : SkFontStyle();
    sk_sp<SkTypeface> tf = fontManager()->matchFamilyStyleCharacter(nullptr, fs, nullptr, 0, ch);
    cache[key] = tf;
    return tf;
}

// A run of text that uses a single typeface.
struct Run {
    std::string text;
    sk_sp<SkTypeface> typeface;
};

SkUnichar decodeUtf8(const std::string& s, size_t& i) {
    unsigned char c = (unsigned char)s[i];
    SkUnichar cp;
    size_t n;
    if (c < 0x80) { cp = c; n = 1; }
    else if ((c >> 5) == 6) { cp = c & 0x1F; n = 2; }
    else if ((c >> 4) == 14) { cp = c & 0x0F; n = 3; }
    else if ((c >> 3) == 30) { cp = c & 0x07; n = 4; }
    else { ++i; return 0xFFFD; }
    for (size_t k = 1; k < n && i + k < s.size(); ++k) cp = (cp << 6) | (s[i + k] & 0x3F);
    i += n;
    return cp;
}

std::vector<Run> shapeRuns(const std::string& text, const TextStyle& style) {
    std::vector<Run> runs;
    sk_sp<SkTypeface> base = typefaceFor(style);
    size_t i = 0;
    while (i < text.size()) {
        size_t start = i;
        SkUnichar cp = decodeUtf8(text, i);
        sk_sp<SkTypeface> tf = base;
        if (base && cp > 0x20 && base->unicharToGlyph(cp) == 0) {
            sk_sp<SkTypeface> fb = fallbackFor(base, cp, style);
            if (fb) tf = fb;
        }
        if (!runs.empty() && runs.back().typeface == tf) runs.back().text.append(text, start, i - start);
        else runs.push_back({text.substr(start, i - start), tf});
    }
    return runs;
}

SkFont makeFont(const sk_sp<SkTypeface>& tf, const TextStyle& style) {
    SkFont font(tf, SkScalar(style.size > 0 ? style.size : 12));
    font.setSubpixel(true);
    font.setEdging(SkFont::Edging::kAntiAlias);
    // Synthesize bold/italic when the face lacks them.
    if (tf) {
        if ((style.style & kStyleBold) && !tf->isBold()) font.setEmbolden(true);
        if ((style.style & kStyleItalic) && !tf->isItalic()) font.setSkewX(-0.2f);
    }
    return font;
}

double measureRuns(const std::vector<Run>& runs, const TextStyle& style) {
    double w = 0;
    for (const auto& r : runs) {
        SkFont f = makeFont(r.typeface, style);
        w += f.measureText(r.text.data(), r.text.size(), SkTextEncoding::kUTF8);
    }
    return w;
}

SkColor skColor(Color c, double opacity = 1.0) {
    return SkColorSetARGB(U8CPU(std::lround(255 * opacity)), red(c), green(c), blue(c));
}

sk_sp<SkShader> patternShader(int32_t pattern, Color color, double opacity) {
    const uint8_t* bits = patternBits(pattern);
    if (!bits) return nullptr;
    SkBitmap bm;
    bm.allocN32Pixels(8, 8);
    SkColor fg = skColor(color, opacity), bg = skColor(kWhite, opacity);
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x) *bm.getAddr32(x, y) = SkPreMultiplyColor((bits[y] & (0x80 >> x)) ? fg : bg);
    bm.setImmutable();
    return bm.asImage()->makeShader(SkTileMode::kRepeat, SkTileMode::kRepeat, SkSamplingOptions());
}

// Gradient patterns (100-103, an extension): from a lighter tint of the colour to the colour,
// across the shape's bounds.
sk_sp<SkShader> gradientShader(int32_t pattern, Color color, double opacity, const SkRect& b) {
    auto mix = [](int c, double t) { return int(std::lround(c + (255 - c) * t)); };
    Color light = makeColor(mix(red(color), 0.55), mix(green(color), 0.55), mix(blue(color), 0.55));
    SkColor colors[2] = {skColor(light, opacity), skColor(color, opacity)};
    if (pattern == kPatternGradientRadial) {
        SkScalar radius = std::max(SkScalar(1), std::max(b.width(), b.height()) / 2);
        return SkGradientShader::MakeRadial({b.centerX(), b.centerY()}, radius, colors, nullptr, 2, SkTileMode::kClamp);
    }
    SkPoint pts[2];
    if (pattern == kPatternGradientHorizontal) pts[0] = {b.left(), b.centerY()}, pts[1] = {b.right(), b.centerY()};
    else pts[0] = {b.centerX(), b.top()}, pts[1] = {b.centerX(), b.bottom()};
    if (pattern == kPatternGradientVerticalDark) std::swap(colors[0], colors[1]);
    return SkGradientShader::MakeLinear(pts, colors, nullptr, 2, SkTileMode::kClamp);
}

bool fillPaint(const FillStyle& f, double opacity, SkPaint& p, const SkRect& bounds = SkRect::MakeEmpty()) {
    p.setAntiAlias(true);
    p.setStyle(SkPaint::kFill_Style);
    if (f.pattern == kPatternNone) return false;
    if (isGradientPattern(f.pattern) && !bounds.isEmpty()) {
        p.setShader(gradientShader(f.pattern, f.color, opacity, bounds));
    } else if (f.pattern == kPatternBackground) {
        p.setColor(skColor(kWhite, opacity));
    } else if (f.pattern == kPatternSolid || f.pattern < 1 || f.pattern > kPatternCount) {
        p.setColor(skColor(f.color, opacity));
    } else {
        p.setShader(patternShader(f.pattern, f.color, opacity));
    }
    return true;
}

bool strokePaint(const LineStyle& l, double opacity, SkPaint& p) {
    if (l.pattern == kPatternNone || l.width <= 0) return false;
    p.setAntiAlias(true);
    p.setStyle(SkPaint::kStroke_Style);
    p.setStrokeWidth(SkScalar(l.width));
    p.setStrokeJoin(SkPaint::kRound_Join);
    if (l.pattern == kPatternBackground) {
        p.setColor(skColor(kWhite, opacity));
    } else if (l.pattern == kPatternSolid || l.pattern < 1 || l.pattern > kPatternCount) {
        p.setColor(skColor(l.color, opacity));
    } else {
        // Textured line patterns map to dashes, which survive vector export.
        p.setColor(skColor(l.color, opacity));
        float w = float(std::max(1.0, l.width));
        int kind = (l.pattern - 4) % 4;
        float intervals[4][2] = {{w * 1, w * 2}, {w * 3, w * 2}, {w * 6, w * 3}, {w * 1, w * 1}};
        p.setPathEffect(SkDashPathEffect::Make(SkSpan<const float>(intervals[kind], 2), 0));
    }
    return true;
}

SkRect skRect(const Rect& r) {
    Rect n = r.normalized();
    return SkRect::MakeLTRB(SkScalar(n.l), SkScalar(n.t), SkScalar(n.r), SkScalar(n.b));
}

sk_sp<SkImage> decodeImage(const std::vector<uint8_t>& bytes) {
    if (bytes.empty()) return nullptr;
    sk_sp<SkData> data = SkData::MakeWithCopy(bytes.data(), bytes.size());
    std::unique_ptr<SkCodec> codec;
    if (SkPngDecoder::IsPng(bytes.data(), bytes.size())) codec = SkPngDecoder::Decode(data, nullptr);
    else if (SkJpegDecoder::IsJpeg(bytes.data(), bytes.size())) codec = SkJpegDecoder::Decode(data, nullptr);
    if (!codec) return nullptr;
    SkImageInfo info = codec->getInfo().makeColorType(kN32_SkColorType).makeAlphaType(kPremul_SkAlphaType);
    SkBitmap bm;
    if (!bm.tryAllocPixels(info)) return nullptr;
    if (codec->getPixels(info, bm.getPixels(), bm.rowBytes()) != SkCodec::kSuccess) return nullptr;
    bm.setImmutable();
    return bm.asImage();
}

sk_sp<SkImage> cachedImage(const std::shared_ptr<const std::vector<uint8_t>>& bytes) {
    static std::mutex mutex;
    static std::map<std::vector<uint8_t>, sk_sp<SkImage>> cache;
    if (!bytes || bytes->empty()) return nullptr;
    std::lock_guard<std::mutex> lock(mutex);
    auto it = cache.find(*bytes);
    if (it != cache.end()) return it->second;
    sk_sp<SkImage> img = decodeImage(*bytes);
    if (cache.size() > 64) cache.clear();
    cache[*bytes] = img;
    return img;
}

void drawArrow(SkCanvas* c, SkPoint tip, SkPoint from, const SkPaint& stroke) {
    float dx = tip.fX - from.fX, dy = tip.fY - from.fY;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len <= 0) return;
    dx /= len;
    dy /= len;
    float size = std::max(6.0f, stroke.getStrokeWidth() * 4);
    SkPoint a{tip.fX - dx * size - dy * size * 0.45f, tip.fY - dy * size + dx * size * 0.45f};
    SkPoint b{tip.fX - dx * size + dy * size * 0.45f, tip.fY - dy * size - dx * size * 0.45f};
    SkPathBuilder pb;
    pb.moveTo(tip);
    pb.lineTo(a);
    pb.lineTo(b);
    pb.close();
    SkPaint fill;
    fill.setAntiAlias(true);
    fill.setColor(stroke.getColor());
    c->drawPath(pb.detach(), fill);
}

void drawTextRuns(SkCanvas* c, const std::vector<Run>& runs, const TextStyle& style, double x, double baseline,
                  double opacity) {
    SkPaint p;
    p.setAntiAlias(true);
    p.setColor(skColor(style.color, opacity));
    double startX = x;
    for (const auto& r : runs) {
        SkFont f = makeFont(r.typeface, style);
        if (style.style & kStyleShadow) {
            SkPaint sh = p;
            sh.setColor(SkColorSetARGB(110, 0, 0, 0));
            c->drawSimpleText(r.text.data(), r.text.size(), SkTextEncoding::kUTF8, SkScalar(x + 1), SkScalar(baseline + 1), f, sh);
        }
        if (style.style & kStyleOutline) {
            SkPaint o = p;
            o.setStyle(SkPaint::kStroke_Style);
            o.setStrokeWidth(std::max(0.5f, float(style.size) / 24));
            c->drawSimpleText(r.text.data(), r.text.size(), SkTextEncoding::kUTF8, SkScalar(x), SkScalar(baseline), f, o);
        } else {
            c->drawSimpleText(r.text.data(), r.text.size(), SkTextEncoding::kUTF8, SkScalar(x), SkScalar(baseline), f, p);
        }
        x += f.measureText(r.text.data(), r.text.size(), SkTextEncoding::kUTF8);
    }
    if (style.style & kStyleUnderline) {
        SkPaint u = p;
        u.setStrokeWidth(std::max(0.75f, float(style.size) / 16));
        c->drawLine(SkScalar(startX), SkScalar(baseline + style.size * 0.12), SkScalar(x),
                    SkScalar(baseline + style.size * 0.12), u);
    }
}

void fontMetrics(const TextStyle& style, double& ascent, double& descent, double& leading) {
    SkFont f = makeFont(typefaceFor(style), style);
    SkFontMetrics m;
    f.getMetrics(&m);
    ascent = -m.fAscent;
    descent = m.fDescent;
    leading = m.fLeading;
}

void drawText(SkCanvas* c, const DrawOp& op) {
    double ascent, descent, leading;
    fontMetrics(op.textStyle, ascent, descent, leading);
    double lh = ascent + descent + leading;
    SkiaMeasurer m;
    if (op.boxed && !op.runs.empty()) {
        // Per-character styles: each line on the baseline of its tallest span.
        Rect r = op.rect.normalized();
        c->save();
        c->clipRect(skRect(r.inset(-1, -1)));
        double top = r.t + 2;
        for (const auto& line : layoutStyledText(op.text, op.runs, op.textStyle, std::max(1.0, r.width() - 4), m)) {
            double lineAscent = 0;
            for (const auto& span : line.spans) {
                double a, d, l;
                fontMetrics(span.style, a, d, l);
                lineAscent = std::max(lineAscent, a);
            }
            if (line.spans.empty()) lineAscent = ascent;
            double x = op.hAlign == kJustCenter ? (r.l + r.r - line.width) / 2 : op.hAlign == kJustRight ? r.r - 2 - line.width : r.l + 2;
            for (const auto& span : line.spans) {
                drawTextRuns(c, shapeRuns(span.text, span.style), span.style, x, top + lineAscent, op.opacity);
                x += span.width;
            }
            top += line.height;
            if (top > r.b + line.height) break;
        }
        c->restore();
        return;
    }
    if (op.boxed) {
        Rect r = op.rect.normalized();
        c->save();
        c->clipRect(skRect(r.inset(-1, -1)));
        auto lines = wrapText(op.text, std::max(1.0, r.width() - 4), op.textStyle, m);
        double y = r.t + 2 + ascent;
        for (const auto& line : lines) {
            auto runs = shapeRuns(line, op.textStyle);
            double w = measureRuns(runs, op.textStyle);
            double x = op.hAlign == kJustCenter ? (r.l + r.r - w) / 2 : op.hAlign == kJustRight ? r.r - 2 - w : r.l + 2;
            drawTextRuns(c, runs, op.textStyle, x, y, op.opacity);
            y += lh;
            if (y - ascent > r.b) break;
        }
        c->restore();
        return;
    }
    auto runs = shapeRuns(op.text, op.textStyle);
    double w = measureRuns(runs, op.textStyle);
    c->save();
    c->translate(SkScalar(op.anchor.x), SkScalar(op.anchor.y));
    if (op.rotation != 0) c->rotate(SkScalar(-op.rotation));
    double x = op.hAlign == 1 ? -w / 2 : op.hAlign == 2 ? -w : 0;
    double baseline;
    switch (op.vAlign) {
        case 0: baseline = ascent; break;
        case 2: baseline = -descent; break;
        case 3: baseline = 0; break;
        default: baseline = (ascent - descent) / 2; break;
    }
    drawTextRuns(c, runs, op.textStyle, x, baseline, op.opacity);
    c->restore();
}

// The shape's bounds (for gradient fills).
SkRect opBounds(const DrawOp& op) {
    if (op.kind != DrawOp::Kind::Path) return skRect(op.rect);
    SkRect r = SkRect::MakeEmpty();
    bool first = true;
    for (const auto& cmd : op.path) {
        if (cmd.verb == PathCommand::Close) continue;
        SkRect p = SkRect::MakeXYWH(SkScalar(cmd.p.x), SkScalar(cmd.p.y), 0, 0);
        if (first) r = SkRect::MakeLTRB(p.left(), p.top(), p.left() + 0.001f, p.top() + 0.001f), first = false;
        else r.join(SkRect::MakeLTRB(p.left(), p.top(), p.left() + 0.001f, p.top() + 0.001f));
    }
    return r;
}

void drawOp(SkCanvas* c, const DrawOp& op) {
    SkPaint fill, stroke;
    bool f = op.hasFill && fillPaint(op.fill, op.opacity, fill, isGradientPattern(op.fill.pattern) ? opBounds(op) : SkRect::MakeEmpty());
    bool s = op.hasStroke && strokePaint(op.stroke, 1.0, stroke);
    switch (op.kind) {
        case DrawOp::Kind::Rect:
            if (f) c->drawRect(skRect(op.rect), fill);
            if (s) c->drawRect(skRect(op.rect), stroke);
            break;
        case DrawOp::Kind::RoundRect: {
            SkRRect rr = SkRRect::MakeRectXY(skRect(op.rect), SkScalar(op.radius), SkScalar(op.radius));
            if (f) c->drawRRect(rr, fill);
            if (s) c->drawRRect(rr, stroke);
            break;
        }
        case DrawOp::Kind::Oval:
            if (f) c->drawOval(skRect(op.rect), fill);
            if (s) c->drawOval(skRect(op.rect), stroke);
            break;
        case DrawOp::Kind::Path: {
            SkPathBuilder pb;
            for (const auto& cmd : op.path) {
                switch (cmd.verb) {
                    case PathCommand::Move: pb.moveTo(SkScalar(cmd.p.x), SkScalar(cmd.p.y)); break;
                    case PathCommand::Line: pb.lineTo(SkScalar(cmd.p.x), SkScalar(cmd.p.y)); break;
                    case PathCommand::Close: pb.close(); break;
                }
            }
            SkPath path = pb.detach();
            if (f) c->drawPath(path, fill);
            if (s) c->drawPath(path, stroke);
            break;
        }
        case DrawOp::Kind::Line: {
            if (!s) break;
            SkPoint a{SkScalar(op.a.x), SkScalar(op.a.y)}, b{SkScalar(op.b.x), SkScalar(op.b.y)};
            c->drawLine(a, b, stroke);
            if (op.arrow & 1) drawArrow(c, a, b, stroke);
            if (op.arrow & 2) drawArrow(c, b, a, stroke);
            break;
        }
        case DrawOp::Kind::Text: drawText(c, op); break;
        case DrawOp::Kind::Image: {
            sk_sp<SkImage> img = cachedImage(op.image);
            if (!img) {
                SkPaint ph;
                ph.setColor(SkColorSetRGB(0xDD, 0xDD, 0xDD));
                c->drawRect(skRect(op.rect), ph);
                break;
            }
            SkSamplingOptions sampling(SkFilterMode::kLinear, SkMipmapMode::kLinear);
            if (op.imageMode == 1) {
                SkPaint tile;
                SkMatrix m = SkMatrix::Translate(SkScalar(op.rect.l), SkScalar(op.rect.t));
                tile.setShader(img->makeShader(SkTileMode::kRepeat, SkTileMode::kRepeat, sampling, &m));
                c->drawRect(skRect(op.rect), tile);
            } else {
                c->drawImageRect(img, skRect(op.rect), sampling);
            }
            break;
        }
    }
}

}  // namespace

double SkiaMeasurer::width(const std::string& utf8, const TextStyle& style) {
    return measureRuns(shapeRuns(utf8, style), style);
}

double SkiaMeasurer::lineHeight(const TextStyle& style) {
    double a, d, l;
    fontMetrics(style, a, d, l);
    return a + d + l;
}

SkiaMeasurer& sharedMeasurer() {
    static SkiaMeasurer m;
    return m;
}

void renderScene(const Scene& scene, SkCanvas* canvas) {
    for (const auto& op : scene.ops) drawOp(canvas, op);
}

bool renderToPixels(const Scene& scene, const Rect& area, double scale, void* pixels, int width, int height,
                    size_t rowBytes) {
    SkImageInfo info = SkImageInfo::Make(width, height, kBGRA_8888_SkColorType, kPremul_SkAlphaType);
    std::unique_ptr<SkCanvas> canvas = SkCanvas::MakeRasterDirect(info, pixels, rowBytes);
    if (!canvas) return false;
    if (scene.transparentBackground) canvas->clear(SK_ColorTRANSPARENT);
    else canvas->clear(skColor(scene.background));
    canvas->scale(SkScalar(scale), SkScalar(scale));
    canvas->translate(SkScalar(-area.l), SkScalar(-area.t));
    renderScene(scene, canvas.get());
    return true;
}

bool encodePNG(const void* pixels, int width, int height, size_t rowBytes, std::vector<uint8_t>& out) {
    SkPixmap pm(SkImageInfo::Make(width, height, kBGRA_8888_SkColorType, kPremul_SkAlphaType), pixels, rowBytes);
    SkDynamicMemoryWStream stream;
    if (!SkPngEncoder::Encode(&stream, pm, {})) return false;
    sk_sp<SkData> data = stream.detachAsData();
    out.assign(data->bytes(), data->bytes() + data->size());
    return true;
}

bool exportPDFPages(const std::vector<Scene>& pages, const Rect& area, std::vector<uint8_t>& out) {
    Rect a = area.normalized();
    double w = std::max(1.0, a.width()), h = std::max(1.0, a.height());
    SkDynamicMemoryWStream stream;
    SkPDF::Metadata md;
    md.fCreator = "4D Chart";
    md.fProducer = "4D Chart (Skia)";
    md.jpegDecoder = [](sk_sp<const SkData>) { return std::unique_ptr<SkCodec>(); };
    md.jpegEncoder = [](SkWStream*, const SkPixmap&, int) { return false; };
    auto doc = SkPDF::MakeDocument(&stream, md);
    if (!doc) return false;
    for (const Scene& scene : pages) {
        SkCanvas* c = doc->beginPage(SkScalar(w), SkScalar(h));
        if (!scene.transparentBackground) c->clear(skColor(scene.background));
        c->translate(SkScalar(-a.l), SkScalar(-a.t));
        renderScene(scene, c);
        doc->endPage();
    }
    doc->close();
    sk_sp<SkData> data = stream.detachAsData();
    out.assign(data->bytes(), data->bytes() + data->size());
    return true;
}

bool exportScene(const Scene& scene, const Rect& area, ExportFormat format, const ExportOptions& options,
                 const std::string& embeddedDocument, std::vector<uint8_t>& out) {
    Rect a = area.normalized();
    double w = std::max(1.0, a.width()), h = std::max(1.0, a.height());
    SkDynamicMemoryWStream stream;
    if (format == ExportFormat::PDF) {
        SkPDF::Metadata md;
        md.fCreator = "4D Chart";
        md.fProducer = "4D Chart (Skia)";
        // JPEG passthrough is not needed; images are embedded losslessly.
        md.jpegDecoder = [](sk_sp<const SkData>) { return std::unique_ptr<SkCodec>(); };
        md.jpegEncoder = [](SkWStream*, const SkPixmap&, int) { return false; };
        auto doc = SkPDF::MakeDocument(&stream, md);
        if (!doc) return false;
        SkCanvas* c = doc->beginPage(SkScalar(w), SkScalar(h));
        if (!options.transparent && !scene.transparentBackground) c->clear(skColor(scene.background));
        c->translate(SkScalar(-a.l), SkScalar(-a.t));
        renderScene(scene, c);
        doc->endPage();
        doc->close();
    } else if (format == ExportFormat::SVG) {
        {
            auto c = SkSVGCanvas::Make(SkRect::MakeWH(SkScalar(w), SkScalar(h)), &stream);
            if (!c) return false;
            if (!options.transparent && !scene.transparentBackground) {
                SkPaint bg;
                bg.setColor(skColor(scene.background));
                c->drawRect(SkRect::MakeWH(SkScalar(w), SkScalar(h)), bg);
            }
            c->translate(SkScalar(-a.l), SkScalar(-a.t));
            renderScene(scene, c.get());
        }
        sk_sp<SkData> data = stream.detachAsData();
        std::string svg(reinterpret_cast<const char*>(data->bytes()), data->size());
        if (options.embedDocument && !embeddedDocument.empty()) {
            size_t close = svg.rfind("</svg>");
            if (close != std::string::npos) {
                std::vector<uint8_t> raw(embeddedDocument.begin(), embeddedDocument.end());
                std::string meta = std::string("<metadata id=\"") + kEmbedKey + "\">" + json::base64Encode(raw) + "</metadata>\n";
                svg.insert(close, meta);
            }
        }
        out.assign(svg.begin(), svg.end());
        return true;
    } else {
        double scale = options.scale > 0 ? options.scale : 1.0;
        int pw = std::max(1, int(std::ceil(w * scale))), ph = std::max(1, int(std::ceil(h * scale)));
        SkImageInfo info = SkImageInfo::Make(pw, ph, kBGRA_8888_SkColorType, kPremul_SkAlphaType);
        sk_sp<SkSurface> surface = SkSurfaces::Raster(info);
        if (!surface) return false;
        SkCanvas* c = surface->getCanvas();
        bool transparent = (options.transparent || scene.transparentBackground) && format == ExportFormat::PNG;
        c->clear(transparent ? SK_ColorTRANSPARENT : skColor(scene.background));
        c->scale(SkScalar(scale), SkScalar(scale));
        c->translate(SkScalar(-a.l), SkScalar(-a.t));
        renderScene(scene, c);
        SkPixmap pm;
        if (!surface->peekPixels(&pm)) return false;
        if (format == ExportFormat::PNG) {
            SkPngEncoder::Options po;
            if (options.embedDocument && !embeddedDocument.empty()) {
                std::vector<uint8_t> raw(embeddedDocument.begin(), embeddedDocument.end());
                std::string encoded = json::base64Encode(raw);
                const char* strings[2] = {kEmbedKey, encoded.c_str()};
                size_t lengths[2] = {std::strlen(kEmbedKey) + 1, encoded.size() + 1};
                po.fComments = SkDataTable::MakeCopyArrays(reinterpret_cast<const void* const*>(strings), lengths, 2);
            }
            if (!SkPngEncoder::Encode(&stream, pm, po)) return false;
        } else {
            SkJpegEncoder::Options jo;
            jo.fQuality = std::clamp(options.jpegQuality, 1, 100);
            if (!SkJpegEncoder::Encode(&stream, pm, jo)) return false;
        }
    }
    sk_sp<SkData> data = stream.detachAsData();
    out.assign(data->bytes(), data->bytes() + data->size());
    return true;
}

bool imageDimensions(const std::vector<uint8_t>& encoded, int32_t& width, int32_t& height) {
    sk_sp<SkImage> img = decodeImage(encoded);
    if (!img) return false;
    width = img->width();
    height = img->height();
    return true;
}

bool normalizeImage(const std::vector<uint8_t>& encoded, std::vector<uint8_t>& png) {
    sk_sp<SkImage> img = decodeImage(encoded);
    if (!img) return false;
    SkPixmap pm;
    SkBitmap bm;
    if (!img->peekPixels(&pm)) {
        if (!bm.tryAllocPixels(img->imageInfo()) || !img->readPixels(bm.pixmap(), 0, 0)) return false;
        pm = bm.pixmap();
    }
    SkDynamicMemoryWStream stream;
    if (!SkPngEncoder::Encode(&stream, pm, {})) return false;
    sk_sp<SkData> data = stream.detachAsData();
    png.assign(data->bytes(), data->bytes() + data->size());
    return true;
}

static uint32_t be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }

bool extractEmbeddedDocument(const std::vector<uint8_t>& bytes, std::string& document) {
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (bytes.size() > 8 && std::memcmp(bytes.data(), sig, 8) == 0) {
        size_t i = 8;
        while (i + 12 <= bytes.size()) {
            uint32_t len = be32(&bytes[i]);
            if (i + 12 + size_t(len) > bytes.size()) break;
            const char* type = reinterpret_cast<const char*>(&bytes[i + 4]);
            if (std::memcmp(type, "tEXt", 4) == 0) {
                const char* data = reinterpret_cast<const char*>(&bytes[i + 8]);
                std::string chunk(data, len);
                size_t nul = chunk.find('\0');
                if (nul != std::string::npos && chunk.substr(0, nul) == kEmbedKey) {
                    std::vector<uint8_t> raw;
                    std::string payload = chunk.substr(nul + 1);
                    while (!payload.empty() && payload.back() == '\0') payload.pop_back();
                    if (json::base64Decode(payload, raw)) {
                        document.assign(raw.begin(), raw.end());
                        return true;
                    }
                }
            }
            if (std::memcmp(type, "IEND", 4) == 0) break;
            i += 12 + size_t(len);
        }
        return false;
    }
    std::string text(bytes.begin(), bytes.end());
    std::string open = std::string("<metadata id=\"") + kEmbedKey + "\">";
    size_t a = text.find(open);
    if (a == std::string::npos) return false;
    a += open.size();
    size_t b = text.find("</metadata>", a);
    if (b == std::string::npos) return false;
    std::vector<uint8_t> raw;
    if (!json::base64Decode(text.substr(a, b - a), raw)) return false;
    document.assign(raw.begin(), raw.end());
    return true;
}

}  // namespace ct
