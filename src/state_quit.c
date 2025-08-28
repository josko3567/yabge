#include "../module/engine/states/ya_state_quit.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/common/ya_errors.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/common/ya_result.h"

YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE(quit);

ya_result_t
ya_ecs_engine_state_quit_registration_finalize_and_add()
{
    YA_RESULT_ON_ERR_EXT(
        YA_ECS_ENGINE_STATE_REGISTRATION_FINALIZE_AND_ADD(
            quit,
            YA_ECS_STATE_TYPE_I64,
            YA_ECS_ENGINE_STATE_QUIT_DEFAULT_VALUE
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }
    return YA_OK;
}


[[nodiscard]]
ya_result_t
ya_ecs_engine_state_quit_should_quit(
    YA_OUT bool *o_result
) {
    YA_DEBUG_ASSERT(
        o_result != nullptr
    ) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "o_result invalid.",
            "o_result is a nullptr, must containt a valid pointer to its type."
        );
    }

    enum ya_ecs_engine_state_quit_value_en quit = YA_ECS_ENGINE_STATE_QUIT_VALUE_CONTINUE;
    YA_RESULT_ON_ERR_EXT(
        ya_query_state_load_i64(
            ya_ecs_engine_state_quit_registration,
            &quit
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    switch(quit)
    {
        case YA_ECS_ENGINE_STATE_QUIT_VALUE_CONTINUE:
        *o_result = false;
        break;

        case YA_ECS_ENGINE_STATE_QUIT_VALUE_QUIT:
        *o_result = true;
        break;

        default:
        return YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_IMPOSSIBLE_ENUM_VALUE,
            "enum ya_ecs_engine_state_quit_value_en invalid",
                "enum ya_ecs_engine_state_quit_value_en read from state "
                "ya_ecs_engine_state_quit_registration contained a invalid "
                "value that did not match any member. Value was: %ld",
            (int64_t)quit
        );
        break;
    }

    return YA_OK;

}
