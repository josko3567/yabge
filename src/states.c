#include "../module/common/ya_result.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/states/ya_state_quit.h"

YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE(quit);

ya_result_t
ya_ecs_engine_states_finalize_and_add()
{
    YA_RESULT_ON_ERR_EXT(
        YA_ECS_ENGINE_STATE_REGISTRATION_FINALIZE_AND_ADD(
            quit, YA_ECS_STATE_TYPE_I64, (union ya_ecs_state_value_un){.i64 = 0}),
        result
    ) { return YA_RESULT_APPEND_TRACE(result); }

    return YA_OK;
}
