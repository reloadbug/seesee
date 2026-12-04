// SVG 栅格化：把 SVG 解成项目统一的预乘 BGRA 像素。
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "loader.h"

bool RenderSvg(const std::vector<uint8_t>& bytes, uint32_t fitW, uint32_t fitH,
               DecodedImage& out);
