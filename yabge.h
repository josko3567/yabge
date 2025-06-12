/// Yet Another Brawler Game Engine - YABGE
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ < 202311L
#error Compiling only for --std=c2x or higher is available due to use of #embed and constexpr.
#endif

/**** DEBUG */
#define YA_DEBUG true
#define YA_DEBUG_USE_ASSERT          YA_DEBUG /// Sanity check for debug builds
#define YA_DEUBG_RESULT_STACK_TRACE  YA_DEBUG /// Stack trace for debug builds

/// Simple sanity checks only used in debug builds because otherwise it would
/// slow down the program when compiling for release
#define YA_DEBUG_ASSERT(expr) if(YA_DEBUG_USE_ASSERT) assert(expr)

/// Yes these are removed when compiling with any amount of optimizations but
/// we do not care
#define YA_ASSERT(expr) assert(expr)

/**** ARGUMENTS */
#define YA_IN    // Used to mark a argument as input
#define YA_OUT   // Used to mark a argument as output
#define YA_INOUT // Used to mark a argument as input/output

/**** DECL */
#define YA_DECL_NODISCARD [[nodiscard]] // For results that must be read.

#include "module/ya_result.h"

// typedef struct ya_option_st {
//     YA_OPTION_SOME,
//     YA_OPTION_NONE
// } ya_option;

// #define YA_OPTION_NEW_TYPE(type) struct ya_option_ ## type ## { \
//     type inner; \
//     ya_option kind; \
// }

// #define YA_OPTION_IS_SOME(value) (value.kind == YA_OPTION_SOME)
// #define YA_OPTION_IS_NONE(value) (value.kind == YA_OPTION_NONE)
// #define YA_OPTION_NEW_SOME(type, value) (ya_option_ ## type ## ){.inner = value, .kind = YA_OPTION_SOME}
// #define YA_OPTION_NEW_NONE(type, value) (ya_option_ ## type ## ){.inner = value, .kind = YA_OPTION_NONE}
// #define YA_OPTION_UNWRAP(value) value.inner

typedef struct yabge_st { 
    SDL_Window *window_handle;
} yabge;


YA_DECL_NODISCARD 
ya_result 
ya_init(
    YA_OUT yabge *o_context
);