#pragma once

#if defined(__linux__)
#define YA_PLATFORM_LINUX 1
#elif defined(_WIN32) || defined(_WIN64)
#define YA_PLATFORM_WINDOWS 1
#endif
