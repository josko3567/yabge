/// I wanted to make a normal logger for my engine but I got inspired by VConsole and the way Source 2 logs.
/// It's not that different, but in Source 2 for example, logs are differentiated by namespace, probably
/// due to the complexity of the engine but i think thats pretty cool, since logs are long and the namespace
/// will make finding a specific log super easy.
/// Source: https://developer.valvesoftware.com/wiki/Valve_Console
#pragma once
#include <stdatomic.h>

#include <SDL3/SDL_iostream.h>

#include "ya_io.h"
#include "ya_result.h"
#include "../xmva/ya_ecgen_template.h"

YA_ECGEN_TEMPLATE(
    log,
    LOG,
    SET_LOGGING_FILE_FAILED
)

void ya_set_logging_enabled(YA_IN bool i_enabled);
bool ya_is_logging_enabled(void);

ya_log_result_t ya_set_logging_stream(YA_IN char* i0_stream);
SDL_IOStream* ya_get_logging_stream(void);

#define YA_LOG_ACTIVE (ya_is_logging_enabled())
#define YA_LOG_IF_ACTIVE if(YA_DEBUG && YA_LOG_ACTIVE)

__attribute__((format(printf, 3, 4)))
void
ya_log(
    YA_IN const char* __restrict i_function,
    YA_IN const char* __restrict i_namespace,
    YA_IN const char* __restrict i_fmt,
    ...
) __attribute__((nonnull (1, 2, 3)));

#define YA_LOG(i_namespace, i_fmt, ...) \
    YA_LOG_IF_ACTIVE{ya_log(__FUNCTION__, i_namespace, i_fmt, ##__VA_ARGS__);}

ya_result_t ya_log_init(
    YA_IN bool  i_enabled,
    YA_IN char *i0_log_file
);

void ya_log_uninit(void);
