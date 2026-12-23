#include <gtest/gtest.h>

// Standard C++ libraries
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

// Miscellaneous libraries
#include "include/configurationReader/readerSections.hpp"

namespace
{
  using GCL::CReaderSections;

  std::size_t errorLine(std::string_view text)
  {
    CReaderSections reader;
    try
    {
      reader.parseText(text);
    }
    catch (CReaderSections::parse_error const &e)
    {
      return e.lineNumber();
    }
    return 0;
  }

  std::string errorText(std::string_view text)
  {
    CReaderSections reader;
    try
    {
      reader.parseText(text);
    }
    catch (CReaderSections::parse_error const &e)
    {
      return e.what();
    }
    return "no error";
  }
}

TEST(readerSections, parseText)
{
  CReaderSections reader;

  reader.parseText("# a comment\n"
                   "\n"
                   "[stage2]\n"
                   "  elf = build/a b.elf   \n"
                   "version=0x10\n"
                   "empty =\n"
                   "path = C:\\dir#1\\x.elf\n"
                   "  # indented comment\n"
                   "[ keys ]\n"
                   "count = 3\n");

  EXPECT_EQ(reader.tagValueString("stage2", "elf"), "build/a b.elf");
  EXPECT_EQ(reader.tagValueString("stage2", "version"), "0x10");
  EXPECT_EQ(reader.tagValueString("stage2", "empty"), "");
  EXPECT_EQ(reader.tagValueString("stage2", "path"), "C:\\dir#1\\x.elf") << "# inside a value is not a comment";
  EXPECT_EQ(reader.tagValueUInt32("keys", "count"), 3u);
  EXPECT_FALSE(reader.tagValueString("stage2", "missing"));
  EXPECT_FALSE(reader.tagValueString("nowhere", "elf")) << "no file is opened";

  EXPECT_EQ(reader.sections(), (std::vector<std::string>{"stage2", "keys"}));
  EXPECT_EQ(reader.tags("stage2"), (std::vector<std::string>{"elf", "version", "empty", "path"}));
  EXPECT_TRUE(reader.tags("nowhere").empty());
  EXPECT_EQ(reader.lineNumber("stage2"), 3u);
  EXPECT_EQ(reader.lineNumber("stage2", "version"), 5u);
  EXPECT_EQ(reader.lineNumber("keys", "count"), 10u);
  EXPECT_FALSE(reader.lineNumber("keys", "elf"));
  EXPECT_FALSE(reader.lineNumber("nowhere"));
}

TEST(readerSections, lineEndsAndByteOrderMark)
{
  CReaderSections reader;

  reader.parseText("\xEF\xBB\xBF[a]\r\nx = 1\r\ny = 2");
  EXPECT_EQ(reader.tagValueString("a", "x"), "1");
  EXPECT_EQ(reader.tagValueString("a", "y"), "2") << "no line end after the last line";

  reader.parseText("[b]\n");
  EXPECT_EQ(reader.sections(), std::vector<std::string>{"b"}) << "a second parseText() replaces the first";
  EXPECT_FALSE(reader.tagValueString("a", "x"));

  reader.parseText("");
  EXPECT_TRUE(reader.sections().empty());
}

TEST(readerSections, parseErrors)
{
  EXPECT_EQ(errorLine("x = 1\n"), 1u) << "a tag before any section";
  EXPECT_EQ(errorLine("[a]\nx = 1\njunk\n"), 3u) << "neither a section nor a tag";
  EXPECT_EQ(errorLine("[a]\n= 1\n"), 2u) << "no tag name";
  EXPECT_EQ(errorLine("[a\n"), 1u) << "no ]";
  EXPECT_EQ(errorLine("[a] x\n"), 1u) << "text after ]";
  EXPECT_EQ(errorLine("[ ]\n"), 1u) << "no section name";
  EXPECT_EQ(errorLine("[\n"), 1u);
  EXPECT_EQ(errorLine("[a]\nx = 1\n\n[b]\n[a]\n"), 5u) << "a section twice";
  EXPECT_EQ(errorLine("[a]\nx = 1\nx = 2\n"), 3u) << "a tag twice";
  EXPECT_EQ(errorLine("[a]\nx = 1\n[b]\nx = 2\n"), 0u) << "the same tag in two sections";

  EXPECT_EQ(errorText("[a]\nx = 1\nx = 2\n"), "line 3: the tag 'x' appears twice in [a] (first on line 2)");
  EXPECT_EQ(errorText("[a]\n[a]\n"), "line 2: section [a] appears twice (first on line 1)");
  EXPECT_EQ(errorText("x = 1"), "line 1: the tag 'x' is not in a section");
}

TEST(readerSections, separatorAndCommentCharacters)
{
  CReaderSections reader(":", ";");

  reader.parseText("; comment\n[s]\nkey: a = b\n");
  EXPECT_EQ(reader.tagValueString("s", "key"), "a = b");
}

TEST(readerSections, fileTagBeforeAnySection)
{
  std::filesystem::path const path = std::filesystem::temp_directory_path() / "gcl_test_readerSections.ini";
  {
    std::ofstream out(path);
    out << "early = 1\n[s]\nx = 2\n";
  }

  CReaderSections reader(path);

  EXPECT_EQ(reader.tagValueString("s", "x"), "2");
  EXPECT_EQ(reader.tagValueString("", "early"), "1") << "a tag before any section is in the section \"\"";

  CReaderSections whole(path);
  EXPECT_TRUE(whole.parseFile());
  EXPECT_EQ(whole.tagValueString("s", "x"), "2");

  std::filesystem::remove(path);
}
