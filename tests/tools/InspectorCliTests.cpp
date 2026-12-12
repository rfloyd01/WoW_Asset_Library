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

#include "InspectorDiagnostics.h"
#include <sstream>
TEST(InspectorCliTests, DiagnosticLegacyStyles) {
 const wow::core::Error error{wow::core::ErrorCode::InvalidMagic,"bad",26};
 const std::pair<DiagnosticStyle,const char*> cases[]{
  {DiagnosticStyle::ByteOffset,"Error: bad\nError code: 7\nByte offset: 26 (0x1a)\n"},
  {DiagnosticStyle::Offset,"Error: bad\nError code: 7\nOffset: 26 (0x1a)\n"},
  {DiagnosticStyle::DecimalOffset,"Error: bad\nOffset: 26\n"},
  {DiagnosticStyle::BinaryOffset,"Error: bad\nBinary offset: 26\n"},
  {DiagnosticStyle::CodeFirst,"Error code: 7\nError message: bad\nError offset: 26\n"},
  {DiagnosticStyle::Blp,"BLP parsing failed: bad\nError offset: 26\n"}};
 for(const auto& [style,expected]:cases) { std::ostringstream out; writeDiagnostic(out,error,style); EXPECT_EQ(out.str(),expected); }
}
TEST(InspectorCliTests, DiagnosticMissingAndZeroOffset) {
 wow::core::Error error{wow::core::ErrorCode::Unknown,"bad",std::nullopt};
 std::ostringstream out; writeDiagnostic(out,error,DiagnosticStyle::Offset);
 EXPECT_EQ(out.str(),"Error: bad\nError code: 0\n");
 out.str(""); error.offset=0; writeDiagnostic(out,error,DiagnosticStyle::Offset); out << 26;
 EXPECT_EQ(out.str(),"Error: bad\nError code: 0\nOffset: 0 (0x0)\n26");
}
