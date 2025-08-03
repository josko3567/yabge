#pragma once
#include "../common/ya_result.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

typedef struct yabge_st { 
    SDL_Window *window_handle;
} yabge_context;


[[nodiscard]] 
ya_result 
ya_init(
    YA_IN  const char *i_vargs[],
    YA_IN  size_t i_cargs,
    YA_IN  size_t i_window_height,
    YA_IN  size_t i_window_width,
    YA_OUT yabge_context **o_context
);