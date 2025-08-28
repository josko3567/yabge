#pragma once
#include "../common/ya_debug.h"
#include "../common/ya_io.h"
#include "../common/ya_result.h"
#include "../engine/ya_init.h"
#include "../common/ya_errors.h"
#include "../engine/ecs/ya_ecs.h"
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>


ya_result_t
ya_dt_framerate_regulator(
    YA_IN  uint16_t i_target_framerate
);

void
ya_dt_set_framerate(uint16_t framerate);

uint16_t
ya_dt_get_framerate();
