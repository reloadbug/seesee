// SVG 栅格化（nanosvg）。输出与 WIC 管线一致的预乘 BGRA。
#include "svgrender.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#define NANOSVG_IMPLEMENTATION
#include "../third_party/nanosvg/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "../third_party/nanosvg/nanosvgrast.h"

bool RenderSvg(const std::vector<uint8_t>& bytes, uint32_t fitW, uint32_t fitH,
               DecodedImage& out) {
    // nanosvg 会就地修改输入，必须给它一份可写、以 NUL 结尾的副本
    std::string xml(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    if (bytes.size() >= 3 && static_cast<uint8_t>(bytes[0]) == 0xEF &&
        static_cast<uint8_t>(bytes[1]) == 0xBB && static_cast<uint8_t>(bytes[2]) == 0xBF) {
        xml.erase(0, 3);  // 去掉 UTF-8 BOM，nanosvg 的 XML 解析器不认
    }
    NSVGimage* image = nsvgParse(xml.data(), "px", 96.0f);
    if (!image) {
        out.error = L"SVG 解析失败";
        return false;
    }
    if (image->width <= 0 || image->height <= 0 || image->width > 65535 ||
        image->height > 65535) {
        nsvgDelete(image);
        out.error = L"SVG 尺寸无效";
        return false;
    }

    const uint32_t srcW = (uint32_t)std::ceil(image->width);
    const uint32_t srcH = (uint32_t)std::ceil(image->height);
    double scale = 1.0;
    if (fitW && fitH) scale = std::min({1.0, (double)fitW / srcW, (double)fitH / srcH});
    uint32_t w = std::max(1u, (uint32_t)std::lround(srcW * scale));
    uint32_t h = std::max(1u, (uint32_t)std::lround(srcH * scale));
    if ((uint64_t)w * h > (64ull << 20)) {  // 64 MP 上限，防内存爆
        nsvgDelete(image);
        out.error = L"SVG 尺寸过大";
        return false;
    }

    std::vector<uint8_t> rgba((size_t)w * h * 4);
    NSVGrasterizer* rast = nsvgCreateRasterizer();
    if (!rast) {
        nsvgDelete(image);
        out.error = L"SVG 栅格化初始化失败";
        return false;
    }
    // nanosvg 输出非预乘 RGBA；转成本项目统一用的预乘 BGRA
    nsvgRasterize(rast, image, 0, 0, (float)w / image->width, rgba.data(), (int)w, (int)h,
                  (int)w * 4);
    nsvgDeleteRasterizer(rast);
    nsvgDelete(image);

    out.pixels.resize(rgba.size());
    for (size_t i = 0; i < (size_t)w * h; ++i) {
        const uint8_t a = rgba[i * 4 + 3];
        out.pixels[i * 4 + 0] = (uint8_t)(rgba[i * 4 + 2] * a / 255);  // B
        out.pixels[i * 4 + 1] = (uint8_t)(rgba[i * 4 + 1] * a / 255);  // G
        out.pixels[i * 4 + 2] = (uint8_t)(rgba[i * 4 + 0] * a / 255);  // R
        out.pixels[i * 4 + 3] = a;
    }
    out.srcW = srcW;
    out.srcH = srcH;
    out.w = w;
    out.h = h;
    out.orientation = 1;
    out.ok = true;
    return true;
}
