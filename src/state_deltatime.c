#include "../module/engine/states/ya_state_deltatime.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/common/ya_errors.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/common/ya_result.h"

YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE(deltatime);
YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE(framerate);

ya_result_t
ya_ecs_engine_state_deltatime_registration_finalize_and_add()
{
    YA_RESULT_ON_ERR_EXT(
        YA_ECS_ENGINE_STATE_REGISTRATION_FINALIZE_AND_ADD(
            deltatime,
            YA_ECS_STATE_TYPE_F64,
            YA_ECS_ENGINE_STATE_DELTATIME_DEFAULT_VALUE
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }
    return YA_OK;
}

ya_result_t
ya_ecs_engine_state_framerate_registration_finalize_and_add()
{
    YA_RESULT_ON_ERR_EXT(
        YA_ECS_ENGINE_STATE_REGISTRATION_FINALIZE_AND_ADD(
            framerate,
            YA_ECS_STATE_TYPE_F64,
            YA_ECS_ENGINE_STATE_FRAMERATE_DEFAULT_VALUE
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }
    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_deltatime_get(
    YA_OUT ya_ecs_state_value_f64_t *o_dt
) {
    YA_DEBUG_ASSERT(
        o_dt != nullptr
    ) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "o_dt invalid.",
            "o_dt is a nullptr, must containt a valid pointer to its type."
        );
    }

    YA_RESULT_ON_ERR_EXT(
        ya_query_state_load_f64(
            ya_ecs_engine_state_deltatime_registration,
            o_dt
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    return YA_OK;

}


[[nodiscard]]
ya_result_t
ya_ecs_engine_state_framerate_get(
    YA_OUT ya_ecs_state_value_f64_t *o_fr
) {
    YA_DEBUG_ASSERT(
        o_fr != nullptr
    ) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "o_fr invalid.",
            "o_fr is a nullptr, must containt a valid pointer to its type."
        );
    }

    YA_RESULT_ON_ERR_EXT(
        ya_query_state_load_f64(
            ya_ecs_engine_state_framerate_registration,
            o_fr
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    return YA_OK;

}
