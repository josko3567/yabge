/// Yet Another Brawler Game Engine - YABGE
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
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

/**** DECL */
#define YA_DECL_NODISCARD [[nodiscard]] // For results that must be read.

#include "module/ya_io.h"
#include "module/xmva/ya_ecgen.h"
#include "module/ya_log.h"
#include "module/ya_errors.h"
#include "module/ya_string.h"
#include "module/ya_cli.h"

typedef struct yabge_st { 
    SDL_Window *window_handle;
} yabge;


YA_DECL_NODISCARD 
ya_result 
ya_init(
    YA_OUT yabge *o_context
);