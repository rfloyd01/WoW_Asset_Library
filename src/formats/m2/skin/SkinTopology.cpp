#include "wow/formats/m2/skin/SkinTopology.h"

#include <string>

#include "wow/core/Error.h"

namespace wow::formats::m2::skin
{
    std::span<const std::uint16_t>
        SkinTopology::vertexLookup() const noexcept
    {
        return m_vertexLookup;
    }

    std::span<const std::uint16_t>
        SkinTopology::triangleIndices() const noexcept
    {
        return m_triangleIndices;
    }

    std::size_t
        SkinTopology::vertexLookupCount() const noexcept
    {
        return m_vertexLookup.size();
    }

    std::size_t
        SkinTopology::triangleIndexCount() const noexcept
    {
        return m_triangleIndices.size();
    }

    std::size_t
        SkinTopology::triangleCount() const noexcept
    {
        return m_triangleIndices.size() / 3;
    }

    core::Result<void>
        SkinTopology::validateM2VertexReferences(
            std::size_t m2VertexCount) const
    {
        for (std::size_t i = 0;
            i < m_vertexLookup.size();
            ++i)
        {
            const auto vertexIndex = m_vertexLookup[i];

            if (vertexIndex >= m2VertexCount)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidData,
                    "SKIN vertex lookup entry " +
                        std::to_string(i) +
                        " references M2 vertex " +
                        std::to_string(vertexIndex) +
                        ", but the M2 contains only " +
                        std::to_string(m2VertexCount) +
                        " vertices.",
                    std::nullopt
                    });
            }
        }

        return core::Result<void>::success();
    }

    std::vector<std::uint16_t>
        SkinTopology::resolveTriangleIndices() const
    {
        std::vector<std::uint16_t> resolved;

        resolved.reserve(m_triangleIndices.size());

        for (const auto index : m_triangleIndices)
        {
            resolved.push_back(m_vertexLookup[index]);
        }

        return resolved;
    }
}

#include "wow/io/ArrayParser.h"

#include <cstdint>
#include <utility>
#include <vector>

#include "wow/io/BinaryReader.h"

namespace wow::formats::m2::skin
{
    namespace
    {
        core::Result<std::vector<std::uint16_t>>
            readUint16Array(
                std::span<const std::byte> data,
                const io::ArrayDescriptor& descriptor,
                const char* name)
        {
            using Array = std::vector<std::uint16_t>;

            if (!descriptor.empty() &&
                descriptor.offset < SkinHeaderSize)
            {
                return core::Result<Array>::failure({
                    core::ErrorCode::InvalidData,
                    std::string{"SKIN array overlaps header: "} +
                        name + ".",
                    descriptor.offset
                    });
            }

            return io::parseArray<std::uint16_t>(data, descriptor,
                sizeof(std::uint16_t),
                std::string{"SKIN array exceeds capacity: "} + name + ".",
                [](io::BinaryReader& reader) { return reader.read<std::uint16_t>(); },
                std::string{"Invalid SKIN array "} + name);
        }
    }

    core::Result<SkinTopology>
        SkinTopologyParser::parse(
            std::span<const std::byte> data,
            const SkinHeader& header)
    {
        if (header.triangleIndices.count % 3 != 0)
        {
            return core::Result<SkinTopology>::failure({
                core::ErrorCode::InvalidData,
                "SKIN triangle index count is not "
                "divisible by three.",
                12
                });
        }

        auto lookupResult = readUint16Array(
            data,
            header.vertexLookup,
            "vertex lookup");

        if (!lookupResult)
        {
            return core::Result<SkinTopology>::failure(std::move(lookupResult).error());
        }

        auto indicesResult = readUint16Array(
            data,
            header.triangleIndices,
            "triangle indices");

        if (!indicesResult)
        {
            return core::Result<SkinTopology>::failure(std::move(indicesResult).error());
        }

        auto lookup = std::move(lookupResult).value();

        auto indices = std::move(indicesResult).value();

        for (std::size_t i = 0;
            i < indices.size();
            ++i)
        {
            const auto index = indices[i];

            if (index >= lookup.size())
            {
                const auto offset =
                    static_cast<std::size_t>(
                        header.triangleIndices.offset) +
                    i * SkinTriangleIndexRecordSize;

                return core::Result<SkinTopology>::failure({
                    core::ErrorCode::InvalidData,
                    "SKIN triangle index " +
                        std::to_string(i) +
                        " references vertex lookup entry " +
                        std::to_string(index) +
                        ", but the lookup contains only " +
                        std::to_string(lookup.size()) +
                        " entries.",
                    offset
                    });
            }
        }

        SkinTopology topology;

        topology.m_vertexLookup = std::move(lookup);

        topology.m_triangleIndices = std::move(indices);

        return core::Result<SkinTopology>::success(
            std::move(topology));
    }
}
