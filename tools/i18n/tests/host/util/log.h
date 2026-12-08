// Host stand-in for util/log.h.
#pragma once
#include <cstdio>
extern int g_log_errors;
#define LOG_ERROR(...) do { ++g_log_errors; std::printf("  [error] %s\n", #__VA_ARGS__); } while (0)
#define LOG_ERROR_ONCE(...) LOG_ERROR(__VA_ARGS__)
#define LOG_WARN(...) do { std::printf("  [warn] %s\n", #__VA_ARGS__); } while (0)
#define LOG_DEBUG(...) do { } while (0)
#define LOG_INFO(...) do { } while (0)
