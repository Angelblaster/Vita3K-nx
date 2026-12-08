// Host stand-in for the parts of libnx that localization.cpp uses.
#pragma once
#include <cstdint>
typedef uint64_t u64;
typedef uint32_t Result;
#define R_FAILED(rc) ((rc) != 0)
#define R_SUCCEEDED(rc) ((rc) == 0)
typedef enum {
  SetLanguage_JA, SetLanguage_ENUS, SetLanguage_FR, SetLanguage_DE, SetLanguage_IT, SetLanguage_ES,
  SetLanguage_ZHCN, SetLanguage_KO, SetLanguage_NL, SetLanguage_PT, SetLanguage_RU, SetLanguage_ZHTW,
  SetLanguage_ENGB, SetLanguage_FRCA, SetLanguage_ES419, SetLanguage_ZHHANS, SetLanguage_ZHHANT, SetLanguage_PTBR,
} SetLanguage;
extern int g_hostSystemLanguage;
static inline Result setInitialize() { return 0; }
static inline void setExit() {}
static inline Result setMakeLanguageCode(SetLanguage language, u64 *code) { *code = 1000 + (u64)language; return 0; }
static inline Result setGetSystemLanguage(u64 *code) { *code = 1000 + (u64)g_hostSystemLanguage; return 0; }
