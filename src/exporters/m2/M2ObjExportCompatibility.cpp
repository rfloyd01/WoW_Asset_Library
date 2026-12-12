#include "wow/exporters/m2/M2ObjExportCompatibility.h"
#include <string>
#include <string_view>
#include <utility>
#include "wow/core/Error.h"
#include "wow/rendering/m2/M2VertexShader.h"
#include "wow/rendering/m2/M2PixelShader.h"

namespace wow::exporters::m2
{
    namespace
    {
        using ValidationResult = core::Result<void>;
        ValidationResult batchError(
            std::size_t batchIndex,
            std::string_view message,
            core::ErrorCode code =
            core::ErrorCode::UnsupportedFormat)
        {
            return ValidationResult::failure({
                code,
                "Render batch " +
                    std::to_string(batchIndex) +
                    ": " +
                    std::string(message),
                std::nullopt
                });
        }

        ValidationResult validateNativeRendering(
            const assembly::ResolvedM2Model& resolved)
        {
            const auto batches =
                resolved.model.renderBatches();

            const auto& nativeBatches =
                resolved.resolvedRenderBatches;

            if (batches.size() != nativeBatches.size())
            {
                return ValidationResult::failure({
                    core::ErrorCode::InvalidData,
                    "Generic and native render batch "
                    "counts do not match.",
                    std::nullopt
                    });
            }

            for (std::size_t i = 0;
                i < nativeBatches.size();
                ++i)
            {
                const auto& native =
                    nativeBatches[i];

                if (native.nativeBatchIndex != i)
                {
                    return batchError(
                        i,
                        "Native batch index does not match "
                        "its array position.",
                        core::ErrorCode::InvalidData);
                }

                const auto& material = resolved.model.materials()[batches[i].materialIndex];
                if (native.nativeTextureUnit().skinSectionIndex != batches[i].sectionIndex)
                {
                    return batchError(
                        i,
                        "Native and generic render "
                        "batches do not match.",
                        core::ErrorCode::InvalidData);
                }

                if (native.resolvedMaterial.state != material.state)
                {
                    return batchError(
                        i,
                        "Resolved material state does not "
                        "match the render batch.",
                        core::ErrorCode::InvalidData);
                }

                if (!native.hasResolvedRenderingMetadata())
                {
                    return batchError(
                        i,
                        "Native rendering configuration "
                        "is not fully resolved.");
                }

                if (native.shaderSelection.vertexShader !=
                    wow::rendering::m2::M2VertexShader::Diffuse_T1)
                {
                    return batchError(
                        i,
                        "Unsupported native vertex shader.");
                }

                if (native.coordinateLayout.vertexShader !=
                    native.shaderSelection.vertexShader)
                {
                    return batchError(
                        i,
                        "Vertex coordinate layout does not "
                        "match the selected shader.",
                        core::ErrorCode::InvalidData);
                }

                if (native.nativeTextureUnit().textureCount != 1 ||
                    native.shaderSelection.textureCount != 1)
                {
                    return batchError(
                        i,
                        "OBJ export requires exactly one "
                        "native texture per render batch.");
                }

                if (native.materialLayer() != 0)
                {
                    return batchError(
                        i,
                        "Nonzero native material layers "
                        "are not supported.");
                }

                const auto blendMode = material.state.blendMode;
                const auto pixelShader = native.shaderSelection.pixelShader;

                switch (blendMode)
                {
                case assets::BlendMode::Opaque:

                    if (pixelShader !=
                        wow::rendering::m2::M2PixelShader::Combiners_Opaque)
                    {
                        return batchError(
                            i,
                            "Unsupported opaque pixel shader.");
                    }

                    break;

                case assets::BlendMode::Masked:

                    if (pixelShader !=
                        wow::rendering::m2::M2PixelShader::Combiners_Mod)
                    {
                        return batchError(
                            i,
                            "Unsupported masked pixel shader.");
                    }

                    break;

                default:

                    return batchError(
                        i,
                        "Unsupported native blend mode.");
                }
            }

            return ValidationResult::success();
        }

    }

    core::Result<void> M2ObjExportCompatibility::validate(const assembly::ResolvedM2Model& model)
    {
        auto result = validateNativeRendering(model);
        if (!result)
            return core::Result<void>::failure(withContext(std::move(result).error(), "native rendering validation"));
        return result;
    }
}
