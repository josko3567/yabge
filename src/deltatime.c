#include "../module/common/ya_debug.h"
#include "../module/common/ya_io.h"
#include "../module/common/ya_result.h"
#include "../module/engine/ya_init.h"
#include "../module/common/ya_errors.h"
#include "../module/engine/ya_deltatime.h"
#include "../module/common/ya_log.h"

#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/states/ya_state_deltatime.h"

#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>

#ifndef YA_DELTATIME_INITAL_FRAMERATE
#define YA_DELTATIME_INITAL_FRAMERATE 60
#endif

#define YA_DELTATIME_LOG_NAMESPACE_INFO  "YA_DELTATIME_INFO"
#define YA_DELTATIME_LOG_NAMESPACE_TRACE "YA_DELTATIME_TRACE"
#define YA_DELTATIME_LOG_NAMESPACE_ERROR "YA_DELTATIME_ERROR"

/// For framerate its bascially the frequency F in Hz, and
/// and deltatime is T so T = 1/F

_Atomic uint16_t ya_dt_framerate = YA_DELTATIME_INITAL_FRAMERATE;

uint16_t
ya_dt_get_framerate()
{
    return atomic_load(&ya_dt_framerate);
}

void
ya_dt_set_framerate(uint16_t framerate)
{
    _Atomic uint16_t *value = &(ya_dt_framerate);

    uint16_t
        desired  = framerate,
        expected = atomic_load(&ya_dt_framerate);

    while (
        !atomic_compare_exchange_weak(
            value,
            &expected,
            desired
        )
    );
}

double
ya_dt_deltatime_from_elapsed(
    uint64_t i_elapsed_time,
    uint64_t i_frequency
) {
    return i_elapsed_time > 0 ?
        (double)i_elapsed_time / (double)i_frequency
            : 0.0;
}

double
ya_dt_framerate_from_deltatime(
    double i_deltatime
) {

    return i_deltatime > 0 ?
        1.0 / i_deltatime
            : 0.0;
}

ya_result_t
ya_dt_framerate_regulator(
    YA_IN  uint16_t i_target_framerate
) {
    ya_result_t
        returns = YA_ERR_CODE_ONLY(
            YA_COMMON_ERROR_CODE_UNKNOWN);

    static uint64_t
        frequency = 0,
        last_time = 0;

    static bool
        first_call = true;

    YA_DEBUG_ASSERT(
        ya_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(
            YA_INIT_ERROR_CODE_YABGE_UNINITIALZIED);
        goto on_err;
    }

    if(first_call)
    {
        first_call = false;
        last_time  = SDL_GetPerformanceCounter();
        frequency  = SDL_GetPerformanceFrequency();

        YA_LOG(
            YA_DELTATIME_LOG_NAMESPACE_TRACE,
                "First call to framerate regulator, frequency: %lu",
                    frequency);

        return YA_OK;
    }

    uint64_t
        current_time = SDL_GetPerformanceCounter(),
        elapsed_time = current_time - last_time;

    double
        current_deltatime = ya_dt_deltatime_from_elapsed(elapsed_time, frequency),
        current_framerate = ya_dt_framerate_from_deltatime(current_deltatime);

    if(i_target_framerate == 0)
    {
        YA_LOG(
            YA_DELTATIME_LOG_NAMESPACE_TRACE,
                "Framerate: %lf",
                    current_framerate);

        last_time = current_time;
        return YA_OK;
    }

    double target_frametime = 1.0 / (double)i_target_framerate;

    // Pajkiti ostatak vremena
    if(current_deltatime < target_frametime)
    {
        double sleep_time = target_frametime - current_deltatime;
        SDL_DelayPrecise((Uint64)(sleep_time * 1e9)); // Convert to nanoseconds
    }

    // Update timing after sleep
    current_time = SDL_GetPerformanceCounter();
    elapsed_time = current_time - last_time;
    current_deltatime = ya_dt_deltatime_from_elapsed(elapsed_time, frequency);
    current_framerate = ya_dt_framerate_from_deltatime(current_deltatime);

    YA_RESULT_ON_ERR_EXT(
        ya_query_state_save_f64(
            ya_ecs_engine_state_deltatime_registration,
            (ya_ecs_state_value_f64_t)current_deltatime
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
    }

    YA_RESULT_ON_ERR_EXT(
        ya_query_state_save_f64(
            ya_ecs_engine_state_framerate_registration,
            (ya_ecs_state_value_f64_t)current_framerate
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
    }

    YA_LOG(
        YA_DELTATIME_LOG_NAMESPACE_TRACE,
           "Framerate: %lf, Deltatime: %lf, Target: %u",
                current_framerate, current_deltatime, i_target_framerate);

    last_time = current_time;
    return YA_OK;

on_err:
    return returns;
}
