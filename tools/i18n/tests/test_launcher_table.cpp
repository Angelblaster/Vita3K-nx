// Host test of the launcher's Korean table (switch-launcher/source/localization_ko.cpp): the table as the
// compiler sees it against the pairs that check_launcher_ko.py read from the source, and the choice of Korean
// from the language of the console.
//
//   test_launcher_table <pairs written by check_launcher_ko.py --dump-pairs>
#include "localization.h"
#include "localization_ko.h"
#include <switch.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
int g_hostSystemLanguage = SetLanguage_ENUS;

static std::string readField(std::ifstream &in) {
  // length-prefixed fields written by the Python side
  unsigned length = 0; in.read((char *)&length, 4);
  std::string value(length, '\0'); in.read(value.data(), length);
  return value;
}
// The same fallback as uiText(const std::string &) of main.cpp
static std::string uiText(const std::string &text) {
  const std::string_view whole = LauncherLocalization::Translate(text);
  if (whole.data() != text.data()) return std::string(whole);
  for (size_t end = text.find(". "); end != std::string::npos; end = text.find(". ", end + 1)) {
    const std::string first = text.substr(0, end + 1), second = text.substr(end + 2);
    const std::string_view shownFirst = LauncherLocalization::Translate(first);
    const std::string_view shownSecond = LauncherLocalization::Translate(second);
    if (shownFirst.data() != first.data() && shownSecond.data() != second.data())
      return std::string(shownFirst) + ' ' + std::string(shownSecond);
  }
  return text;
}
int main(int argc, char **argv) {
  if (argc < 2) { printf("usage: test_launcher_table <pairs file>\n"); return 2; }
  using LauncherLocalization::Translate; using LauncherLocalization::FindLanguage; using LauncherLocalization::Languages; using LauncherLocalization::CurrentLanguage; using LauncherLocalization::DisplayName; using LauncherLocalization::Language; using LauncherLocalization::KOREAN_ENTRY_COUNT;
  int failures = 0;
  // 1. the picker lists Korean
  if (FindLanguage("ko") < 0) { printf("FAIL: ko is not a language\n"); failures++; }
  printf("languages:"); for (const Language &language : Languages()) printf(" %s=%s", language.code, language.name); printf("\n");
  // 2. a console set to Korean gets Korean with the preference 'system'
  g_hostSystemLanguage = SetLanguage_KO; LauncherLocalization::SetLanguage("system");
  if (CurrentLanguage() != "ko") { printf("FAIL: system language KO resolves to %s\n", std::string(CurrentLanguage()).c_str()); failures++; }
  printf("display name with system=KO: %s\n", DisplayName().c_str());
  g_hostSystemLanguage = SetLanguage_ENUS; LauncherLocalization::SetLanguage("system");
  if (CurrentLanguage() != "en") { printf("FAIL: system language ENUS resolves to %s\n", std::string(CurrentLanguage()).c_str()); failures++; }
  if (Translate("Settings") != "Settings") { printf("FAIL: English is translated\n"); failures++; }
  // 3. every pair the checker read is what the compiled table answers
  LauncherLocalization::SetLanguage("ko");
  std::ifstream in(argv[1], std::ios::binary);
  unsigned count = 0; in.read((char *)&count, 4);
  if (count != KOREAN_ENTRY_COUNT) { printf("FAIL: %u pairs expected, table has %zu\n", count, KOREAN_ENTRY_COUNT); failures++; }
  for (unsigned index = 0; index < count; index++) {
    const std::string source = readField(in), text = readField(in);
    const std::string_view shown = Translate(source);
    if (shown != text) { printf("FAIL: %s -> %.*s, expected %s\n", source.c_str(), (int)shown.size(), shown.data(), text.c_str()); failures++; }
    if (shown.data()[shown.size()] != '\0') { printf("FAIL: not terminated: %s\n", source.c_str()); failures++; }
  }
  // 4. text without a translation passes through; other languages still work
  if (Translate("Persona 4 Golden") != "Persona 4 Golden") { printf("FAIL: pass-through\n"); failures++; }
  const std::string composed = uiText(std::string("Could not activate an imported file. Rollback was incomplete; preserved .import.old files will be recovered at the next launcher start."));
  printf("composed: %s\n", composed.c_str());
  if (composed.find("Rollback") != std::string::npos || composed.find("Could not") != std::string::npos) { printf("FAIL: composed message\n"); failures++; }
  const std::string composed2 = uiText(std::string("Could not activate the downloaded launcher. The previous launcher was restored, but that rollback could not be committed to SD."));
  printf("composed: %s\n", composed2.c_str());
  if (composed2.find("previous") != std::string::npos) { printf("FAIL: composed message 2\n"); failures++; }
  if (uiText(std::string("My Game. Part 2")) != "My Game. Part 2") { printf("FAIL: a title with a period changed\n"); failures++; }
  printf("renderer help: %.*s\n", 120, std::string(Translate("Vulkan / " DEKO3D_NAME " only")).c_str());
  LauncherLocalization::SetLanguage("fr");
  if (Translate("Settings") != "Paramètres") { printf("FAIL: French: %s\n", std::string(Translate("Settings")).c_str()); failures++; }
  LauncherLocalization::SetLanguage("zh-Hans");
  printf("zh-Hans Settings: %s\n", std::string(Translate("Settings")).c_str());
  printf(failures ? "%d FAILURES\n" : "localization host test passed (%d failures)\n", failures);
  return failures != 0;
}
