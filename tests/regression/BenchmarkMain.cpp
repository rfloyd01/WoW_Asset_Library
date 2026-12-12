#include "SnapshotCapture.h"
#include "SnapshotSerializer.h"
#include "wow/sources/wowexport/WowExportModelLoader.h"
#include "wow/loaders/M2ModelLoader.h"
#include "wow/exporters/ObjModelExporter.h"
#include "wow/loaders/AssetLoadingContext.h"
#include "wow/formats/blp/BlpParser.h"
#include "wow/formats/blp/BlpDecoder.h"
#include "wow/io/BinaryFile.h"
#include "../fixtures/FilesystemFixture.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace wow::regression
{
    namespace
    {
        namespace fs = std::filesystem;
        using Clock = std::chrono::steady_clock;
        template<class T> T require(core::Result<T> result)
        {
            if (!result) throw std::runtime_error(result.error().message);
            return std::move(result).value();
        }

        template<class F> void measure(const char* label, F operation)
        {
            constexpr int warmups = 3, iterations = 20;
            std::vector<double> samples;
            for (int i = -warmups; i < iterations; ++i)
            {
                const auto ms = operation();
                if (i >= 0) samples.push_back(ms);
            }
            std::sort(samples.begin(), samples.end());
            const auto n = samples.size();
            std::cout << label << ',' << samples.front() << ','
                << (samples[n/2-1]+samples[n/2])/2 << ','
                << std::accumulate(samples.begin(),samples.end(),0.0)/n << ','
                << samples.back() << '\n';
        }

        template<class F> double timed(F operation)
        {
            const auto start = Clock::now();
            operation();
            return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        }

        void benchmark(const fs::path& root, const fs::path& baseline)
        {
            const auto expected = SnapshotSerializer::load(baseline);
            const auto model = root / expected.modelRelativePath;
            fs::path manifest, skin;
            for (const auto& r : expected.nativeResources)
            {
                const auto path = root / r.relativePath;
                if (!(SnapshotCapture::resource(root,path,r.resourceType,r.fileDataId)==r))
                    throw std::runtime_error("Input mismatch: " + path.string());
                if (r.resourceType == "Manifest") manifest = path;
                if (r.resourceType == "SKIN") skin = path;
            }
            if (manifest.empty() || skin.empty()) throw std::runtime_error("Missing manifest or SKIN in baseline");
            auto loaded = require(sources::wowexport::WowExportModelLoader::load(model,manifest,root));
            auto m2 = require(io::BinaryFile::load(model));
            auto sk = require(io::BinaryFile::load(skin));
            std::cout << "\nAsset: " << expected.assetName << '\n';
            std::cout << "operation,min_ms,median_ms,mean_ms,max_ms\n";
            measure("M2_SKIN_read", [&]{ return timed([&]{
                auto a = require(io::BinaryFile::load(model));
                auto b = require(io::BinaryFile::load(skin));
            }); });
            measure("M2_SKIN_parse_and_assemble_memory", [&]{ return timed([&]{
                auto result = require(loaders::M2ModelLoader::load(m2.data(),sk.data()));
            }); });
            measure("manifest_aware_load", [&]{ return timed([&]{
                auto result = require(sources::wowexport::WowExportModelLoader::load(model,manifest,root));
            }); });
            measure("BLP_read_parse_decode_all_mips", [&]{ return timed([&]{
                for (const auto& t : expected.textures)
                {
                    auto bytes = require(io::BinaryFile::load(root/t.relativePath));
                    auto texture = require(formats::blp::BlpParser::parseOwned(std::move(bytes).releaseData()));
                    for (const auto& mip : texture.mipmaps())
                    {
                        auto image = require(formats::blp::BlpDecoder::decodeMipmap(texture,mip.level));
                    }
                }
            }); });
            measure("OBJ_MTL_TGA_export", [&]{
                tests::fixtures::TemporaryDirectory temp;
                if (temp.path().empty()) throw std::runtime_error("Cannot allocate temporary directory");
                exporters::ObjModelExportOptions options;
                options.filenameStem = model.stem().string();
                loaders::AssetLoadingContext context(std::make_shared<resource_management::AssetResourceIndex>(*loaded.resourceIndex));
                return timed([&]{ auto report = require(exporters::ObjModelExporter::exportModel(
                    loaded.resolvedModel.model,context,temp.path(),options)); });
            });
            measure("load_and_export", [&]{
                tests::fixtures::TemporaryDirectory temp;
                if (temp.path().empty()) throw std::runtime_error("Cannot allocate temporary directory");
                exporters::ObjModelExportOptions options;
                options.filenameStem = model.stem().string();
                return timed([&]{
                    loaders::AssetLoadingContext context;
                    auto result = require(sources::wowexport::WowExportModelLoader::loadAsset(model,manifest,root,context));
                    auto report = require(exporters::ObjModelExporter::exportModel(result.model,context,temp.path(),options));
                });
            });
        }
    }

    int runBenchmark(int argc, char** argv)
    {
        if (argc != 3)
        {
            std::cerr << "Usage: wow_regression_benchmark <asset-root> <baseline-directory>\n";
            return 2;
        }
        try
        {
            std::cout << std::fixed << std::setprecision(6)
                << "Warm-cache benchmark: 3 warmups, 20 measured iterations per operation\n";
            benchmark(argv[1],fs::path(argv[2])/"DesolaceRock01.json");
            benchmark(argv[1],fs::path(argv[2])/"SwampSorrowCanopyTree02.json");
            return 0;
        }
        catch (const std::exception& e)
        {
            std::cerr << "Benchmark failed: " << e.what() << '\n';
            return 1;
        }
    }
}

int main(int argc, char** argv)
{
    return wow::regression::runBenchmark(argc,argv);
}
