#pragma once

#define YA_NOWARN_DO_PRAGMA(x) _Pragma(#x)
#define YA_NOWARN(warnoption, ...)                    \
    YA_NOWARN_DO_PRAGMA(clang diagnostic push)                 \
    YA_NOWARN_DO_PRAGMA(clang diagnostic ignored #warnoption)  \
    __VA_ARGS__                                    \
    YA_NOWARN_DO_PRAGMA(clang diagnostic pop)
