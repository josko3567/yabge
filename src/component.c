#include "../module/engine/ecs/ya_component.h"
#include "../module/engine/ecs/ya_ecs.h"
#include <stdlib.h>

size_t
ya_ecs_component_data_max_size(
    YA_IN size_t *i_size
) {
    static size_t size = 1;

    if(
        i_size != nullptr && 
        (*i_size) > size
    ) {
        size = (*i_size);
    }

    return size;
}

// ya_result_t
// ya_ecs_component_init() 
// {

//     // YA_ECS_COMPONENT_REGISTER_FINALIZE(
//     //     dummy_component, 
//     //     YA_ECS_COMPONENT_ID_YABGE_NAMESPACE, 
//     //     YA_ECS_COMPONENT_ID_YABGE_CREATOR, 
//     //     "dmycmp", 
//     //     struct ya_ecs_component_dummy_component
//     // );

//     return YA_OK;

// }


