#include "wow/io/BinaryMathReader.h"

namespace wow::io
{
    static_assert(sizeof(float) == 4, "Binary math requires 32-bit floats.");

    core::Result<math::Vector2> readVector2(BinaryReader& reader)
    {
        if (reader.remaining() < 2 * sizeof(float))
        {
            return core::Result<math::Vector2>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete Vector2.",
                reader.absolutePosition()
            });
        }

        return core::Result<math::Vector2>::success({
            reader.read<float>().value(),
            reader.read<float>().value()
        });
    }

    core::Result<math::Vector3> readVector3(BinaryReader& reader)
    {
        if (reader.remaining() < 3 * sizeof(float))
        {
            return core::Result<math::Vector3>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete Vector3.",
                reader.absolutePosition()
            });
        }

        return core::Result<math::Vector3>::success({
            reader.read<float>().value(),
            reader.read<float>().value(),
            reader.read<float>().value()
        });
    }

    core::Result<math::BoundingBox> readBoundingBox(BinaryReader& reader)
    {
        if (reader.remaining() < 6 * sizeof(float))
        {
            return core::Result<math::BoundingBox>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete BoundingBox.",
                reader.absolutePosition()
            });
        }

        return core::Result<math::BoundingBox>::success({
            readVector3(reader).value(),
            readVector3(reader).value()
        });
    }
}
