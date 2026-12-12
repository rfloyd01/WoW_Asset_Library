#pragma once
#include "wow/io/BinaryFile.h"
#include "wow/formats/m2/M2NativeData.h"
#include "wow/formats/m2/skin/SkinNativeData.h"
#include <utility>
namespace wow::tools::parsing {
inline auto container(io::BinaryFile&& file) { return formats::m2::M2ContainerParser::parseOwned(std::move(file).releaseData()); }
inline auto header(const formats::m2::M2Container& value) { return formats::m2::M2HeaderParser::parse(value.modelData()); }
inline auto vertices(const formats::m2::M2Container& value, const formats::m2::M2Header& h) { return formats::m2::M2VertexParser::parse(value.modelData(),h.vertices); }
inline auto skinHeader(const io::BinaryFile& file) { return formats::m2::skin::SkinHeaderParser::parse(file.data()); }
inline auto topology(const io::BinaryFile& file, const formats::m2::skin::SkinHeader& h) { return formats::m2::skin::SkinTopologyParser::parse(file.data(),h); }
inline auto submeshes(const io::BinaryFile& file, const formats::m2::skin::SkinHeader& h) { return formats::m2::skin::SkinSubmeshParser::parse(file.data(),h.submeshes); }
}
