#include "ImGuiSkia.h"

#include "imgui.h"

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkImage.h"
#include "include/core/SkPaint.h"
#include "include/core/SkShader.h"
#include "include/core/SkVertices.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <vector>

namespace ct::ui {

namespace {

std::mutex gTextureMutex;
std::map<ImTextureID, sk_sp<SkImage>> gTextures;
ImTextureID gNextTexture = 1;

sk_sp<SkImage> makeImage(ImTextureData* tex) {
    SkBitmap bm;
    if (tex->Format == ImTextureFormat_RGBA32) {
        SkImageInfo info = SkImageInfo::Make(tex->Width, tex->Height, kRGBA_8888_SkColorType, kUnpremul_SkAlphaType);
        if (!bm.tryAllocPixels(info)) return nullptr;
        for (int y = 0; y < tex->Height; ++y)
            std::memcpy(bm.getAddr(0, y), tex->GetPixelsAt(0, y), size_t(tex->Width) * 4);
    } else {
        SkImageInfo info = SkImageInfo::Make(tex->Width, tex->Height, kRGBA_8888_SkColorType, kUnpremul_SkAlphaType);
        if (!bm.tryAllocPixels(info)) return nullptr;
        for (int y = 0; y < tex->Height; ++y) {
            const unsigned char* src = static_cast<const unsigned char*>(tex->GetPixelsAt(0, y));
            uint32_t* dst = static_cast<uint32_t*>(bm.getAddr(0, y));
            for (int x = 0; x < tex->Width; ++x) dst[x] = (uint32_t(src[x]) << 24) | 0x00FFFFFFu;
        }
    }
    bm.setImmutable();
    return bm.asImage();
}

void updateTexture(ImTextureData* tex) {
    std::lock_guard<std::mutex> lock(gTextureMutex);
    if (tex->Status == ImTextureStatus_WantCreate || tex->Status == ImTextureStatus_WantUpdates) {
        ImTextureID id = tex->TexID;
        if (id == ImTextureID_Invalid) id = gNextTexture++;
        gTextures[id] = makeImage(tex);
        tex->SetTexID(id);
        tex->SetStatus(ImTextureStatus_OK);
    } else if (tex->Status == ImTextureStatus_WantDestroy && tex->UnusedFrames > 0) {
        gTextures.erase(tex->TexID);
        tex->SetTexID(ImTextureID_Invalid);
        tex->SetStatus(ImTextureStatus_Destroyed);
    }
}

sk_sp<SkImage> textureFor(ImTextureID id) {
    std::lock_guard<std::mutex> lock(gTextureMutex);
    auto it = gTextures.find(id);
    return it == gTextures.end() ? nullptr : it->second;
}

}  // namespace

void renderImGui(ImDrawData* data, SkCanvas* canvas) {
    if (!data) return;
    if (data->Textures)
        for (ImTextureData* tex : *data->Textures)
            if (tex->Status != ImTextureStatus_OK) updateTexture(tex);
    std::vector<SkPoint> pos, uv;
    std::vector<SkColor> colors;
    std::vector<uint16_t> indices;
    ImDrawCallback reset = ImGui::GetPlatformIO().DrawCallback_ResetRenderState;
    for (const ImDrawList* list : data->CmdLists) {
        for (const ImDrawCmd& cmd : list->CmdBuffer) {
            if (cmd.UserCallback) {
                if (cmd.UserCallback != reset) cmd.UserCallback(list, &cmd);
                continue;
            }
            sk_sp<SkImage> image = textureFor(cmd.GetTexID());
            float tw = image ? float(image->width()) : 1, th = image ? float(image->height()) : 1;
            pos.clear();
            uv.clear();
            colors.clear();
            indices.clear();
            // Re-index the command's vertex range into a compact 16-bit buffer.
            std::map<unsigned, uint16_t> remap;
            for (unsigned i = 0; i < cmd.ElemCount; ++i) {
                unsigned vi = cmd.VtxOffset + list->IdxBuffer[int(cmd.IdxOffset + i)];
                auto it = remap.find(vi);
                if (it == remap.end()) {
                    const ImDrawVert& v = list->VtxBuffer[int(vi)];
                    uint16_t ni = uint16_t(pos.size());
                    remap[vi] = ni;
                    pos.push_back({v.pos.x - data->DisplayPos.x, v.pos.y - data->DisplayPos.y});
                    uv.push_back({v.uv.x * tw, v.uv.y * th});
                    ImU32 c = v.col;
                    colors.push_back(SkColorSetARGB((c >> IM_COL32_A_SHIFT) & 0xFF, (c >> IM_COL32_R_SHIFT) & 0xFF,
                                                    (c >> IM_COL32_G_SHIFT) & 0xFF, (c >> IM_COL32_B_SHIFT) & 0xFF));
                    indices.push_back(ni);
                    if (pos.size() >= 65000) break;
                } else {
                    indices.push_back(it->second);
                }
            }
            if (indices.empty()) continue;
            sk_sp<SkVertices> vertices = SkVertices::MakeCopy(SkVertices::kTriangles_VertexMode, int(pos.size()),
                                                              pos.data(), uv.data(), colors.data(),
                                                              int(indices.size()), indices.data());
            SkPaint paint;
            paint.setAntiAlias(false);
            if (image) paint.setShader(image->makeShader(SkSamplingOptions(SkFilterMode::kLinear)));
            canvas->save();
            canvas->clipRect(SkRect::MakeLTRB(cmd.ClipRect.x - data->DisplayPos.x, cmd.ClipRect.y - data->DisplayPos.y,
                                              cmd.ClipRect.z - data->DisplayPos.x, cmd.ClipRect.w - data->DisplayPos.y));
            canvas->drawVertices(vertices, image ? SkBlendMode::kModulate : SkBlendMode::kDst, paint);
            canvas->restore();
        }
    }
}

void loadPlatformFont(float sizePixels) {
    ImGuiIO& io = ImGui::GetIO();
    const char* candidates[] = {
#if defined(__APPLE__)
        "/System/Library/Fonts/SFNS.ttf", "/System/Library/Fonts/Helvetica.ttc",
        "/System/Library/Fonts/HelveticaNeue.ttc",
#elif defined(_WIN32)
        "C:\\Windows\\Fonts\\segoeui.ttf", "C:\\Windows\\Fonts\\arial.ttf",
#endif
    };
    for (const char* path : candidates) {
        FILE* f = std::fopen(path, "rb");
        if (!f) continue;
        std::fseek(f, 0, SEEK_END);
        long size = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        if (size <= 0) {
            std::fclose(f);
            continue;
        }
        void* data = IM_ALLOC(size_t(size));
        size_t read = std::fread(data, 1, size_t(size), f);
        std::fclose(f);
        if (read != size_t(size)) {
            IM_FREE(data);
            continue;
        }
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = true;
        if (io.Fonts->AddFontFromMemoryTTF(data, int(size), sizePixels, &cfg)) return;
    }
    ImFontConfig cfg;
    cfg.SizePixels = sizePixels;
    io.Fonts->AddFontDefault(&cfg);
}

}  // namespace ct::ui
