#pragma once
#include "../ya_event.h"

#define YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_LOG_NAMESPACE_TRACE \
    "YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_TRACE"
#define YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_LOG_NAMESPACE_INFO \
    "YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_INFO"
#define YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_LOG_NAMESPACE_ERROR \
    "YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_ERROR"

YA_EVENT_ENGINE_EVENT_HANDLER_CREATE_VARIABLE_HEADER(keypress_passtrough_keydown);
YA_EVENT_ENGINE_EVENT_HANDLER_CREATE_VARIABLE_HEADER(keypress_passtrough_keyup);

[[nodiscard]]
ya_result_t
ya_event_engine_event_handler_keypress_passtrough_function(
    SDL_Event *event
);

[[nodiscard]]
ya_result_t
ya_event_engine_event_handler_keypress_passtrough_finalize_and_add();
