#pragma once

#include <cstddef>

namespace LauncherLocalization
{
// One message of the launcher: the English text of the sources and its Korean.
struct KoreanEntry
{
  const char* source;
  const char* text;
};

extern const KoreanEntry KOREAN_ENTRIES[];
extern const std::size_t KOREAN_ENTRY_COUNT;
}
