// Tests for include/translation.h: the .mo reader, the active catalogue and userLanguage(). The .mo files are built here
// (the layout of GNU gettext's msgfmt output), so the tests need no gettext tools.

#include <gtest/gtest.h>

// Standard C++ libraries
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "include/translation.h"

namespace
{
  using entries_t = std::vector<std::pair<std::string, std::string>>;

  struct moOptions
  {
    bool bigEndian = false;
    std::uint32_t revision = 0;
    bool sorted = true;   // msgfmt writes the originals sorted; the reader must not rely on it
  };

  void put32(std::vector<char> &image, std::size_t at, std::uint32_t v, bool bigEndian)
  {
    for (int i = 0; i != 4; ++i)
    {
      int const shift = bigEndian ? (24 - 8 * i) : (8 * i);
      image[at + i] = static_cast<char>((v >> shift) & 0xFF);
    }
  }

  /// @brief  A .mo image: header, the table of originals, the table of translations, then the strings (NUL terminated).
  std::vector<char> makeMo(entries_t entries, moOptions const &o = {})
  {
    if (o.sorted)
    {
      std::ranges::sort(entries);
    }

    std::size_t const n = entries.size();
    std::size_t const originals = 28;
    std::size_t const translations = originals + 8 * n;
    std::vector<char> image(translations + 8 * n, 0);

    put32(image, 0, 0x950412DE, o.bigEndian);
    put32(image, 4, o.revision, o.bigEndian);
    put32(image, 8, static_cast<std::uint32_t>(n), o.bigEndian);
    put32(image, 12, static_cast<std::uint32_t>(originals), o.bigEndian);
    put32(image, 16, static_cast<std::uint32_t>(translations), o.bigEndian);
    put32(image, 20, 0, o.bigEndian);   // no hash table
    put32(image, 24, static_cast<std::uint32_t>(image.size()), o.bigEndian);

    auto const addString = [&](std::size_t table, std::size_t i, std::string const &s)
    {
      put32(image, table + 8 * i, static_cast<std::uint32_t>(s.size()), o.bigEndian);
      put32(image, table + 8 * i + 4, static_cast<std::uint32_t>(image.size()), o.bigEndian);
      image.insert(image.end(), s.begin(), s.end());
      image.push_back('\0');
    };

    for (std::size_t i = 0; i != n; ++i)
    {
      addString(originals, i, entries[i].first);
    }
    for (std::size_t i = 0; i != n; ++i)
    {
      addString(translations, i, entries[i].second);
    }
    return image;
  }

  std::string const HEADER = "Project-Id-Version: GCL test\nContent-Type: text/plain; charset=UTF-8\n";

  entries_t germanEntries()
  {
    using namespace std::string_literals;

    return {{"", HEADER},
            {"Unable to open configuration file {}.", "Konfigurationsdatei {} kann nicht geöffnet werden."},
            {"Yes", "Ja"},
            {"file\0files"s, "Datei\0Dateien"s},          // a plural entry
            {"menu\x04Open"s, "Öffnen"},                  // msgctxt "menu"
            {"Untranslated", ""}};                       // an empty translation counts as none
  }

  std::string get(std::optional<std::string_view> v) { return v ? std::string{*v} : std::string{"<none>"}; }

  /// A temporary directory, removed afterwards.
  class TempDir
  {
  public:
    TempDir()
    {
      path_ = std::filesystem::temp_directory_path() /
              std::format("gcl-translation-{}", std::hash<std::thread::id>{}(std::this_thread::get_id()));
      std::filesystem::remove_all(path_);
      std::filesystem::create_directories(path_);
    }
    ~TempDir() { std::filesystem::remove_all(path_); }
    std::filesystem::path const &path() const { return path_; }

    std::filesystem::path write(std::filesystem::path const &relative, std::vector<char> const &bytes) const
    {
      std::filesystem::path const file = path_ / relative;
      std::filesystem::create_directories(file.parent_path());
      std::ofstream(file, std::ios::binary).write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
      return file;
    }

  private:
    std::filesystem::path path_;
  };

  void setEnv(char const *name, char const *value)
  {
#if defined(_WIN32)
    _putenv_s(name, (value == nullptr) ? "" : value);
#else
    if (value == nullptr)
    {
      unsetenv(name);
    }
    else
    {
      setenv(name, value, 1);
    }
#endif
  }

  /// Clears the active catalogue around each test that uses it.
  class Translation : public ::testing::Test
  {
  protected:
    void SetUp() override { GCL::clearTranslations(); }
    void TearDown() override { GCL::clearTranslations(); }
  };
}

TEST(MessageCatalogue, FindsTranslations)
{
  auto const c = GCL::CMessageCatalogue::parse(makeMo(germanEntries()));
  ASSERT_TRUE(c);

  EXPECT_EQ(c->size(), 5u) << "the header entry is not a message";
  EXPECT_EQ(get(c->find("Yes")), "Ja");
  EXPECT_EQ(get(c->find("Unable to open configuration file {}.")), "Konfigurationsdatei {} kann nicht geöffnet werden.");
  EXPECT_EQ(get(c->find("No")), "<none>");
  EXPECT_EQ(get(c->find("Untranslated")), "<none>");
  EXPECT_EQ(get(c->find("")), "<none>") << "the empty msgid is the header, not a message";
  EXPECT_EQ(c->header(), HEADER);
}

TEST(MessageCatalogue, PluralEntryGivesItsSingularForm)
{
  auto const c = GCL::CMessageCatalogue::parse(makeMo(germanEntries()));
  ASSERT_TRUE(c);

  EXPECT_EQ(get(c->find("file")), "Datei");
  EXPECT_EQ(get(c->find("files")), "<none>") << "msgid_plural is not a key of its own";
}

TEST(MessageCatalogue, Context)
{
  auto const c = GCL::CMessageCatalogue::parse(makeMo(germanEntries()));
  ASSERT_TRUE(c);

  EXPECT_EQ(get(c->find("menu", "Open")), "Öffnen");
  EXPECT_EQ(get(c->find("Open")), "<none>") << "a message with a context is found only with it";
  EXPECT_EQ(get(c->find("dialog", "Open")), "<none>");
}

TEST(MessageCatalogue, BigEndianRevisionOneAndUnsorted)
{
  for (bool const bigEndian : {false, true})
  {
    auto const c = GCL::CMessageCatalogue::parse(makeMo(germanEntries(), {.bigEndian = bigEndian, .revision = 0x10001, .sorted = false}));
    ASSERT_TRUE(c) << "bigEndian " << bigEndian;
    EXPECT_EQ(get(c->find("Yes")), "Ja");
    EXPECT_EQ(get(c->find("menu", "Open")), "Öffnen");
  }
}

TEST(MessageCatalogue, EmptyCatalogue)
{
  auto const c = GCL::CMessageCatalogue::parse(makeMo({}));
  ASSERT_TRUE(c);
  EXPECT_EQ(c->size(), 0u);
  EXPECT_EQ(c->header(), "");
  EXPECT_EQ(get(c->find("Yes")), "<none>");
}

TEST(MessageCatalogue, InvalidImagesAreRefused)
{
  std::vector<char> const good = makeMo(germanEntries());

  EXPECT_FALSE(GCL::CMessageCatalogue::parse({})) << "empty";
  EXPECT_FALSE(GCL::CMessageCatalogue::parse(std::vector<char>(good.begin(), good.begin() + 27))) << "shorter than the header";

  std::vector<char> bad = good;
  bad[0] = 0;
  EXPECT_FALSE(GCL::CMessageCatalogue::parse(bad)) << "magic";

  EXPECT_FALSE(GCL::CMessageCatalogue::parse(makeMo(germanEntries(), {.revision = 0x20000}))) << "major revision 2";

  bad = good;
  put32(bad, 8, 0x10000000, false);
  EXPECT_FALSE(GCL::CMessageCatalogue::parse(bad)) << "tables past the end";

  bad = good;
  put32(bad, 16, static_cast<std::uint32_t>(bad.size()) - 4, false);
  EXPECT_FALSE(GCL::CMessageCatalogue::parse(bad)) << "translation table past the end";

  bad = good;
  put32(bad, 28, 1, false);                                           // first original (the header's ""): length 1,
  put32(bad, 28 + 4, static_cast<std::uint32_t>(bad.size()), false);   // at the end of the image
  EXPECT_FALSE(GCL::CMessageCatalogue::parse(bad)) << "a string past the end";

  bad = good;
  put32(bad, 28, 0xFFFFFFF0, false);
  EXPECT_FALSE(GCL::CMessageCatalogue::parse(bad)) << "a string length past the end";
}

TEST(MessageCatalogue, CharacterSet)
{
  auto withCharset = [](std::string const &charset)
  {
    return GCL::CMessageCatalogue::parse(makeMo({{"", "Content-Type: text/plain; charset=" + charset + "\n"}, {"Yes", "Ja"}}));
  };

  EXPECT_TRUE(withCharset("UTF-8"));
  EXPECT_TRUE(withCharset("utf8"));
  EXPECT_TRUE(withCharset("ASCII"));
  EXPECT_TRUE(withCharset("US-ASCII"));
  EXPECT_FALSE(withCharset("ISO-8859-1")) << "catalogues are not converted";
  EXPECT_FALSE(withCharset("CHARSET")) << "the .pot placeholder";
  EXPECT_TRUE(GCL::CMessageCatalogue::parse(makeMo({{"Yes", "Ja"}}))) << "no header: assumed UTF-8";
}

TEST(MessageCatalogue, LoadFromFile)
{
  TempDir const dir;
  auto const file = dir.write("de.mo", makeMo(germanEntries()));

  auto const c = GCL::CMessageCatalogue::load(file);
  ASSERT_TRUE(c);
  EXPECT_EQ(get(c->find("Yes")), "Ja");

  EXPECT_FALSE(GCL::CMessageCatalogue::load(dir.path() / "missing.mo"));
  EXPECT_FALSE(GCL::CMessageCatalogue::load(dir.write("bad.mo", {'x', 'y'})));
}

TEST_F(Translation, NoCatalogueReturnsTheText)
{
  EXPECT_EQ(GCL::translate("Yes"), "Yes");
  EXPECT_EQ(GCL::translate("menu", "Open"), "Open");
  EXPECT_EQ(GCL::translateFormat("Value {} of {}", 1, 2), "Value 1 of 2");
}

TEST_F(Translation, ActiveCatalogue)
{
  TempDir const dir;
  auto const file = dir.write("de.mo", makeMo(germanEntries()));

  ASSERT_TRUE(GCL::loadTranslations(file));
  EXPECT_EQ(GCL::translate("Yes"), "Ja");
  EXPECT_EQ(GCL::translate("No"), "No");
  EXPECT_EQ(GCL::translate("menu", "Open"), "Öffnen");
  EXPECT_EQ(GCL::translate("menu", "Close"), "Close");
  EXPECT_EQ(GCL::translateFormat("Unable to open configuration file {}.", std::string{"a.ini"}),
            "Konfigurationsdatei a.ini kann nicht geöffnet werden.");

  GCL::clearTranslations();
  EXPECT_EQ(GCL::translate("Yes"), "Yes");
}

TEST_F(Translation, AFailedLoadKeepsTheActiveCatalogue)
{
  TempDir const dir;

  ASSERT_TRUE(GCL::loadTranslations(dir.write("de.mo", makeMo(germanEntries()))));
  EXPECT_FALSE(GCL::loadTranslations(dir.path() / "missing.mo"));
  EXPECT_FALSE(GCL::loadTranslations(dir.write("bad.mo", {'x'})));
  EXPECT_EQ(GCL::translate("Yes"), "Ja");
}

TEST_F(Translation, ABadTranslationOfAFormatStringThrows)
{
  TempDir const dir;

  ASSERT_TRUE(GCL::loadTranslations(dir.write("x.mo", makeMo({{"Value {}", "Wert {} {}"}}))));
  EXPECT_THROW((void)GCL::translateFormat("Value {}", 1), std::format_error);
}

TEST_F(Translation, GettextDirectoryLayout)
{
  TempDir const dir;
  dir.write("de/LC_MESSAGES/bootseal.mo", makeMo({{"Yes", "Ja"}}));
  dir.write("fr_CA/LC_MESSAGES/bootseal.mo", makeMo({{"Yes", "Oui (CA)"}}));
  dir.write("fr/LC_MESSAGES/bootseal.mo", makeMo({{"Yes", "Oui"}}));

  ASSERT_TRUE(GCL::loadTranslations(dir.path(), "bootseal", "de_DE")) << "de_DE falls back to de";
  EXPECT_EQ(GCL::translate("Yes"), "Ja");

  ASSERT_TRUE(GCL::loadTranslations(dir.path(), "bootseal", "fr_CA")) << "the exact language first";
  EXPECT_EQ(GCL::translate("Yes"), "Oui (CA)");

  ASSERT_TRUE(GCL::loadTranslations(dir.path(), "bootseal", "fr"));
  EXPECT_EQ(GCL::translate("Yes"), "Oui");

  EXPECT_FALSE(GCL::loadTranslations(dir.path(), "bootseal", "es_ES"));
  EXPECT_FALSE(GCL::loadTranslations(dir.path(), "other", "de"));
  EXPECT_FALSE(GCL::loadTranslations(dir.path(), "bootseal", ""));
  EXPECT_EQ(GCL::translate("Yes"), "Oui") << "unchanged by the failed loads";
}

TEST_F(Translation, ThreadsTranslateWhileTheCatalogueChanges)
{
  TempDir const dir;
  auto const file = dir.write("de.mo", makeMo(germanEntries()));

  ASSERT_TRUE(GCL::loadTranslations(file));

  std::vector<std::thread> threads;
  for (int t = 0; t != 4; ++t)
  {
    threads.emplace_back([]
    {
      for (int i = 0; i != 2000; ++i)
      {
        std::string const s = GCL::translate("Yes");
        ASSERT_TRUE((s == "Ja") || (s == "Yes")) << s;
      }
    });
  }
  for (int i = 0; i != 50; ++i)
  {
    GCL::clearTranslations();
    ASSERT_TRUE(GCL::loadTranslations(file));
  }
  for (std::thread &t : threads)
  {
    t.join();
  }
}

TEST(UserLanguage, FromTheEnvironment)
{
  char const *names[] = {"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"};
  std::vector<std::pair<std::string, std::optional<std::string>>> saved;

  for (char const *n : names)
  {
    char const *v = std::getenv(n);
    saved.emplace_back(n, v ? std::optional<std::string>{v} : std::nullopt);
    setEnv(n, nullptr);
  }

  setEnv("LANG", "de_DE.UTF-8");
  EXPECT_EQ(GCL::userLanguage(), "de_DE") << "the character set is removed";

  setEnv("LC_MESSAGES", "fr_FR.ISO-8859-1@euro");
  EXPECT_EQ(GCL::userLanguage(), "fr_FR") << "LC_MESSAGES before LANG; the modifier is removed";

  setEnv("LC_ALL", "C");
  EXPECT_EQ(GCL::userLanguage(), "") << "LC_ALL before LC_MESSAGES; C means no translation";

  setEnv("LC_ALL", "POSIX");
  EXPECT_EQ(GCL::userLanguage(), "");

  setEnv("LANGUAGE", "pt_BR:pt:en");
  EXPECT_EQ(GCL::userLanguage(), "") << "LANGUAGE is ignored when the locale is C / POSIX";

  setEnv("LC_ALL", nullptr);
  EXPECT_EQ(GCL::userLanguage(), "pt_BR") << "LANGUAGE first: its first entry";

  setEnv("LC_MESSAGES", nullptr);
  setEnv("LANG", nullptr);
  EXPECT_EQ(GCL::userLanguage(), "pt_BR") << "LANGUAGE alone";

  setEnv("LANGUAGE", nullptr);
#if !defined(_WIN32)
  EXPECT_EQ(GCL::userLanguage(), "") << "nothing set";
#endif

  for (auto const &[n, v] : saved)
  {
    setEnv(n.c_str(), v ? v->c_str() : nullptr);
  }
}
