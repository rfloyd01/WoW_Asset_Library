#include "wow/formats/skin/SkinSubmeshParser.h"

#include <utility>

#include "wow/core/Error.h"
#include "wow/formats/skin/SkinHeader.h"

namespace wow::formats::skin
{
    namespace
    {
        math::Vector3 readVector3(
            io::BinaryReader& reader)
        {
            return {
                reader.read<float>().value(),
                reader.read<float>().value(),
                reader.read<float>().value()
            };
        }
    }

    core::Result<SkinSubmesh>
        SkinSubmeshParser::read(
            io::BinaryReader& reader)
    {
        if (reader.remaining() < SkinSubmeshRecordSize)
        {
            return core::Result<SkinSubmesh>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete SKIN submesh record.",
                reader.position()
                });
        }

        SkinSubmesh submesh;

        submesh.submeshId =
            reader.read<std::uint16_t>().value();

        submesh.level =
            reader.read<std::uint16_t>().value();

        submesh.vertexStart =
            reader.read<std::uint16_t>().value();

        submesh.vertexCount =
            reader.read<std::uint16_t>().value();

        submesh.triangleStart =
            reader.read<std::uint16_t>().value();

        submesh.triangleCount =
            reader.read<std::uint16_t>().value();

        submesh.boneCount =
            reader.read<std::uint16_t>().value();

        submesh.boneStart =
            reader.read<std::uint16_t>().value();

        submesh.boneInfluences =
            reader.read<std::uint16_t>().value();

        submesh.centerBoneIndex =
            reader.read<std::uint16_t>().value();

        submesh.centerPosition =
            readVector3(reader);

        submesh.sortCenterPosition =
            readVector3(reader);

        submesh.sortRadius =
            reader.read<float>().value();

        return core::Result<SkinSubmesh>::success(
            submesh);
    }

    core::Result<std::vector<SkinSubmesh>>
        SkinSubmeshParser::parse(
            std::span<const std::byte> data,
            const m2::M2Array& descriptor)
    {
        const auto arrayResult =
            descriptor.resolve(
                data,
                SkinSubmeshRecordSize);

        if (!arrayResult)
        {
            return core::Result<
                std::vector<SkinSubmesh>>::failure(
                    arrayResult.error());
        }

        std::vector<SkinSubmesh> submeshes;

        if (descriptor.count > submeshes.max_size())
        {
            return core::Result<
                std::vector<SkinSubmesh>>::failure({
                    core::ErrorCode::InvalidData,
                    "SKIN submesh count exceeds vector capacity.",
                    descriptor.offset
                    });
        }

        submeshes.reserve(descriptor.count);

        io::BinaryReader reader{
            arrayResult.value()
        };

        for (std::uint32_t i = 0;
            i < descriptor.count;
            ++i)
        {
            auto submeshResult = read(reader);

            if (!submeshResult)
            {
                auto error = submeshResult.error();

                if (error.offset)
                {
                    *error.offset += descriptor.offset;
                }

                return core::Result<
                    std::vector<SkinSubmesh>>::failure(
                        std::move(error));
            }

            submeshes.push_back(
                std::move(submeshResult).value());
        }

        return core::Result<
            std::vector<SkinSubmesh>>::success(
                std::move(submeshes));
    }
}