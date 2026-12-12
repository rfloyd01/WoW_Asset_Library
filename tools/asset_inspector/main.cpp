#include "CliArguments.h"
#include "BlpInspector.h"
#include "BlpInventory.h"
#include "M2Inspector.h"
#include "SkinInspector.h"
#include "M2ObjExporter.h"
#include "ModelInspector.h"
#include "ManifestInspector.h"
#include "ModelObjExporter.h"
#include <iostream>
#include <vector>
int main(int argc, char* argv[]) {
 using namespace wow::tools;
 std::vector<std::string_view> args;
 for (int i=1;i<argc;++i) args.emplace_back(argv[i]);
 const auto parsed = parseCommand(args);
 switch(parsed.command) {
 case Command::Default: return runBlpInspector();
 case Command::Inventory: return runBlpInventory(argv[2]);
 case Command::M2: return runM2Inspector(argv[2]);
 case Command::Skin: return argc==3 ? runSkinInspector(argv[2]) : runSkinInspector(argv[2],std::filesystem::path{argv[3]});
 case Command::Geometry: return runM2ObjExporter(argv[2],argv[3],argv[4]);
 case Command::Model: return runModelInspector(argv[2],argv[3]);
 case Command::Manifest: return runManifestInspector(argv[2],argv[3]);
 case Command::Textured: return runModelObjExporter(argv[2],argv[3],argv[4],argv[5]);
 case Command::Invalid:
  if (!parsed.errorUsage.empty()) { std::cerr << parsed.errorUsage; return 1; }
  break;
 case Command::Help: break;
 }
        std::cout
            << "Usage:\n"
            << "  wow_asset_inspector\n"
            << "  wow_asset_inspector --blp-inventory <directory>\n"
            << "  wow_asset_inspector --m2-inspect <file>\n"
            << "  wow_asset_inspector --skin-inspect <skin-file> [m2-file]\n"
            << "  wow_asset_inspector --m2-export-obj <m2-file> <skin-file> <output-obj>\n"
            << "  wow_asset_inspector --model-inspect <m2> <skin>\n"
            << "  wow_asset_inspector --manifest-inspect <manifest-path> <export-root>\n"
            << "  wow_asset_inspector --model-export-obj <m2-file> <manifest-file> <export-root> <output-directory>\n";

    return parsed.command == Command::Help ? 0 : 1;
}
