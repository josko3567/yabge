/// I wanted to make a normal logger for my engine but I got inspired by VConsole and the way Source 2 logs.
/// It's not that different, but in Source 2 for example, logs are differentiated by namespace, probably
/// due to the complexity of the engine but i think thats pretty cool, since logs are long and the namespace
/// will make finding a specific log super easy.
/// Source: https://developer.valvesoftware.com/wiki/Valve_Console 
#pragma once
#include <stdatomic.h>
#include <stdio.h>

#include "../module/ya_arg_io.h"
#include "../module/ya_result.h"

static inline void ya_set_logging_enabled(YA_IN bool i_enabled);
static inline bool ya_is_logging_enabled(void);

static inline void  ya_set_logging_stream(YA_IN FILE* iOPT_stream);
static inline char* ya_get_logging_stream(void);

#define YA_LOG_ACTIVE (ya_is_logging_enabled())
#define YA_LOG_IF_ACTIVE if(YA_LOG_ACTIVE)

__attribute__((format(printf, 2, 3)))
void ya_log(
    YA_IN const char* __restrict i_namespace
        __attribute__((nonnull)), 
    YA_IN const char* __restrict i_fmt
        __attribute__((nonnull)), 
    ...
);

#define YA_LOG(i_namespace, i_fmt, ...) \
    YA_LOG_IF_ACTIVE{ya_log(i_namespace, i_fmt, __VA_ARGS__)}

ya_result ya_log_init(
    YA_IN bool i_enabled,
    YA_IN FILE *iOPT_logging_stream
);

void ya_log_uninit(void);