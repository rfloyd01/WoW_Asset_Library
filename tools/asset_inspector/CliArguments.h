#pragma once
#include <array>
#include <span>
#include <string_view>
namespace wow::tools {
enum class Command { Default, Inventory, M2, Skin, Geometry, Model, Manifest, Textured, Help, Invalid };
struct CommandSpec { std::string_view name; Command command; std::size_t minArgs, maxArgs; std::string_view errorUsage; };
inline constexpr std::array specs{
 CommandSpec{"--blp-inventory",Command::Inventory,1,1,{}},
 CommandSpec{"--m2-inspect",Command::M2,1,1,{}},
 CommandSpec{"--skin-inspect",Command::Skin,1,2,{}},
 CommandSpec{"--m2-export-obj",Command::Geometry,3,3,{}},
 CommandSpec{"--model-inspect",Command::Model,2,2,"Usage: wow_asset_inspector --model-inspect <m2> <skin>\n"},
 CommandSpec{"--manifest-inspect",Command::Manifest,2,2,"Usage:\n  wow_asset_inspector --manifest-inspect <manifest-path> <export-root>\n"},
 CommandSpec{"--model-export-obj",Command::Textured,4,4,"Usage:\n  wow_asset_inspector --model-export-obj <m2-file> <manifest-file> <export-root> <output-directory>\n"},
 CommandSpec{"--help",Command::Help,0,0,{}}
};
struct ParsedCommand { Command command; std::string_view errorUsage{}; };
[[nodiscard]] inline ParsedCommand parseCommand(std::span<const std::string_view> args) {
 if (args.empty()) return {Command::Default};
 for (const auto& spec : specs) {
  if (args.front() != spec.name) continue;
  const auto count = args.size()-1;
  if (count >= spec.minArgs && count <= spec.maxArgs) return {spec.command};
  return {Command::Invalid,spec.errorUsage};
 }
 return {Command::Invalid};
}
}
