#pragma once
#include "./ecs/ya_ecs.h"

enum ya_ecs_engine_system_levels {
    /*** Preamble */
        // Delete all entites that need to be deleted.
    YA_ECS_ENGINE_SYSTEM_LEVEL_DESTROYER_COMPONENTS = YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVEL_FROM_UINT(0),
    YA_ECS_ENGINE_SYSTEM_LEVEL_DESTROYER_ENTITY     = YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVEL_FROM_UINT(1),
        // After deletion, data integrity is stable so we can start systems
        // that do any form of ecs data referencing (entity indexes, component indexes, etc...)
    YA_ECS_ENGINE_SYSTEM_LEVEL_COLLISION_DETECTION  = YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVEL_FROM_UINT(2),

    /*** Postamble */
    YA_ECS_ENGINE_SYSTEM_LEVEL_SPRITE_RENDERER            = YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVEL_FROM_UINT(0),
        YA_ECS_ENGINE_SYSTEM_LEVEL_SOUND_PLAYER           = YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVEL_FROM_UINT(0),
        YA_ECS_ENGINE_SYSTEM_LEVEL_KEYBOARD_EVENT_CLEANUP = YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVEL_FROM_UINT(0),
    YA_ECS_ENGINE_SYSTEM_LEVEL_TEXT_RENDERER              = YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVEL_FROM_UINT(1),
};
