#pragma once

#include "../../lib/sds/sds.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "ecs/ya_ecs.h"
#include "ya_types.h"
#include "../common/ya_io.h"
#include "../common/ya_result.h"
#include "../xmva/ya_ecgen_template.h"

YA_ECGEN_TEMPLATE(
    init, INIT,
    ARGUMENT_PARSING_FAILED,
    LOGGING_INIT_FAILED,
    INVALID_ARGUMENTS,
    YABGE_UNINITIALZIED
)

#define YA_INIT_AUDIO_FREQUENCY 44100
#define YA_INIT_AUDIO_FORMAT    SDL_AUDIO_F32
#define YA_INIT_AUDIO_CHANNELS  2

enum yabge_context_kind {
    YABGE_CONTEXT_SDL3
};

struct ya_yabge_context_st {
    enum yabge_context_kind kind;
    struct {
        // SDL window handle...
        SDL_Window  *window_handle;
        // The surface contained by the window...
        SDL_Renderer *renderer;
        /// The audio device we queue sounds to.
        SDL_AudioDeviceID audio_device;
    } sdl3;
};

struct ya_window_data_ast {
    sds             title;
    ya_type_rect_t   size;
    SDL_WindowFlags flags;
};

struct ya_yabge_context_st *
ya_init_yabge_context();

[[nodiscard]]
ya_result_t
ya_init(
    YA_IN  const char *i_vargs[],
    YA_IN  size_t      i_cargs,
    YA_IN  struct ya_window_data_ast  i_window_data
);

bool
ya_is_initialized();


void
ya_uninit();
