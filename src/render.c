#include "../module/engine/ya_init.h"
#include "../module/common/ya_result.h"
#include "../module/common/ya_errors.h"
#include <SDL3/SDL_error.h>


ya_result_t
ya_render_clear()
{

    YA_DEBUG_ASSERT(ya_is_initialized()) {
        return YA_ERR_CODE_ONLY(YA_INIT_ERROR_CODE_YABGE_UNINITIALZIED);
    }

    if(
        SDL_SetRenderDrawColor(
            ya_init_yabge_context()->sdl3.renderer,
            0, 0, 0, 255
        ) == false
    ) {
        return YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_SDL3_FAILURE,
            "SDL_SetRenderDrawColor failed...",
            "SDL_GetError: '%s'",
            SDL_GetError()
        );
    }

    if(
        SDL_RenderClear(
            ya_init_yabge_context()->sdl3.renderer
        ) == false
    ) {
        return YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_SDL3_FAILURE,
            "SDL_RenderClear failed...",
            "SDL_GetError: '%s'",
            SDL_GetError()
        );
    }

    return YA_OK;
}

ya_result_t
ya_render_update()
{
    YA_DEBUG_ASSERT(ya_is_initialized()) {
        return YA_ERR_CODE_ONLY(YA_INIT_ERROR_CODE_YABGE_UNINITIALZIED);
    }

    if(
        SDL_RenderPresent(
            ya_init_yabge_context()->sdl3.renderer
        ) == false
    ) {
        return YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_SDL3_FAILURE,
            "SDL_RenderPresent failed...",
            "SDL_GetError: '%s'",
            SDL_GetError()
        );
    }

    if(
        SDL_UpdateWindowSurface(
            ya_init_yabge_context()->sdl3.window_handle
        )
        == false
    ) {
        return YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_SDL3_FAILURE,
            "SDL_UpdateWindowSurface failed...",
            "SDL_GetError: '%s', %p",
            SDL_GetError(),
            ya_init_yabge_context()->sdl3.window_handle
        );
    }

    return YA_OK;
}
