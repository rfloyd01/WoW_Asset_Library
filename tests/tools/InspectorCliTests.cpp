#include <gtest/gtest.h>
#include <vector>
#include "CliArguments.h"
#include "BlpFormatPresentation.h"
using namespace wow::tools;
TEST(InspectorCliTests, DefaultAndHelp) {
 EXPECT_EQ(parseCommand({}).command,Command::Default);
 const std::string_view args[]{"--help"}; EXPECT_EQ(parseCommand(args).command,Command::Help);
}
TEST(InspectorCliTests, EveryCommandAcceptsDeclaredArity) {
 for(const auto& spec:specs) for(auto n=spec.minArgs;n<=spec.maxArgs;++n) {
  std::vector<std::string_view> args(n+1,"path with spaces"); args[0]=spec.name;
  EXPECT_EQ(parseCommand(args).command,spec.command);
 }
}
TEST(InspectorCliTests, RejectsWrongArity) {
 for(const auto& spec:specs) {
  std::vector<std::string_view> args(spec.maxArgs+2,"path"); args[0]=spec.name;
  EXPECT_EQ(parseCommand(args).command,Command::Invalid);
  if(spec.minArgs) { args.resize(spec.minArgs); EXPECT_EQ(parseCommand(args).command,Command::Invalid); }
 }
}
TEST(InspectorCliTests, UnknownAndSpecificUsage) {
 const std::string_view unknown[]{"--unknown"}; EXPECT_EQ(parseCommand(unknown).command,Command::Invalid);
 const std::string_view model[]{"--model-inspect"}; EXPECT_EQ(parseCommand(model).errorUsage,"Usage: wow_asset_inspector --model-inspect <m2> <skin>\n");
}
TEST(InspectorCliTests, BlpLabelsPreserveUnsupportedPresentation) {
 wow::formats::blp::BlpHeader h{};
 EXPECT_STREQ(inventoryFormatName(h),"JPEG");
 h.type=wow::formats::blp::BlpContentType::Direct; h.encoding=wow::formats::blp::BlpEncoding::Dxt;
 h.alphaEncoding=7; h.alphaDepth=8; EXPECT_STREQ(inventoryFormatName(h),"BC3 / DXT5");
 h.alphaDepth=0; EXPECT_STREQ(inventoryFormatName(h),"BC3 / DXT5");
 h.alphaEncoding=99; EXPECT_STREQ(inventoryFormatName(h),"Unknown DXT");
}
