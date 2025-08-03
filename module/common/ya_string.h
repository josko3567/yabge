#pragma once

#include "ya_io.h"


/// Rust like format for C.
__attribute__((format(printf, 1, 2)))
__attribute__((__warn_unused_result__))
char*
ya_format(
    YA_IN const char *__restrict i_fmt, 
    ...
);

// Dynamic strings for c
#include "../../lib/sds/sds.h"