#include "../yabge.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/ya_init.h"
#include "../module/common/ya_log.h"
#include <limits.h>

ya_result_t
kewl_func() {
    YA_LOG("ECS_TEST", "Hello to the worldy!");
    return YA_OK;
}

YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE(kewl_component);
YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE(dup_component);
YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE(pool_component);
YA_ECS_USER_SYSTEM_CREATE_VARIABLE(kewl_system);
YA_ECS_USER_STATE_REGISTRATION_VARIABLE(is_fooing);
YA_ECS_USER_STATE_REGISTRATION_VARIABLE(is_booing);

/// LUA: Comp.
struct kewl_component_data { int i, j, k; };
/// LUA: Comp.
struct dup_component_data { int i, j, k, l, m, n, o, p, g, d, r; };
/// LUA: Comp.
struct pool_component_data { char hi; char pi; char *why; };

int
main(
    int argc, const char *argv[]
)
{

    YA_ECS_USER_COMPONENT_REGISTRATION_FINALIZE(
        kewl_component, struct kewl_component_data, nullptr
    );
    YA_ECS_USER_COMPONENT_REGISTRATION_FINALIZE(
        dup_component, struct dup_component_data, nullptr
    );
    YA_ECS_USER_COMPONENT_REGISTRATION_FINALIZE(
        pool_component, struct pool_component_data, nullptr
    );

    YA_RESULT_PRINTER(ya_init(
        argv,
        argc,
        (struct ya_window_data_ast) {
            .flags = 0,
            .size  = {.width = 1280, .height = 720},
            .title = "ecs test"
        }
    ));

    YA_RESULT_PRINTER(YA_ECS_USER_SYSTEM_FINALIZE_AND_ADD(
        kewl_system, kewl_func, 0
    ));

    YA_ECS_USER_STATE_REGISTRATION_FINALIZE_AND_ADD(
        is_fooing, YA_ECS_STATE_TYPE_I64,
        (union ya_ecs_state_value_un){.i64 = 0}
    );
    YA_ECS_USER_STATE_REGISTRATION_FINALIZE_AND_ADD(
        is_booing, YA_ECS_STATE_TYPE_F64,
        (union ya_ecs_state_value_un){.f64 = 0.0}
    );

    ya_ecs_state_value_f64_t f = 0.0;
    ya_ecs_state_value_i64_t i = 0.0;

    YA_RESULT_PRINTER(ya_query_state_load_i64(ya_ecs_user_state_is_fooing_registration, &i));
    YA_RESULT_PRINTER(ya_query_state_load_f64(ya_ecs_user_state_is_booing_registration, &f));
    YA_RESULT_PRINTER(ya_query_state_save_i64(ya_ecs_user_state_is_fooing_registration, i+1));
    YA_RESULT_PRINTER(ya_query_state_save_f64(ya_ecs_user_state_is_booing_registration, f+1));

    ya_ecs_entity_t entity[] = {0,0,0};
    YA_RESULT_PRINTER(ya_ecs_entity_spawn(
        (struct ya_ecs_component_registry_and_data_ast[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED]) {
            (struct ya_ecs_component_registry_and_data_ast) {
                .registration = ya_ecs_user_component_kewl_component_registration,
                .data = &(struct kewl_component_data) {
                    .i = 0, .j = 32, .k = 122
                }
            }
        },
        1,
        &entity[0]
    ));

    YA_RESULT_PRINTER(ya_ecs_entity_spawn(
        (struct ya_ecs_component_registry_and_data_ast[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED]) {
            (struct ya_ecs_component_registry_and_data_ast) {
                .registration = ya_ecs_user_component_kewl_component_registration,
                .data = &(struct kewl_component_data) {
                    .i = 0, .j = 32, .k = 122
                }
            },
            (struct ya_ecs_component_registry_and_data_ast) {
                .registration = ya_ecs_user_component_pool_component_registration,
                .data = &(struct pool_component_data) {
                    .hi  = 'e', .pi  = 'p', .why = "Hello world!"
                }
            }
        },
        2,
        &entity[1]
    ));

    struct ya_ll_entities_found_st *entities_found = ya_ll_entities_found_spawn_node(-1);
    YA_RESULT_PRINTER(YA_QUERY_ENTITY(
        entity,
            ya_query_component_in_entity_exists(entity, ya_ecs_user_component_kewl_component_registration) &&
            ya_query_component_in_entity_exists(entity, ya_ecs_user_component_pool_component_registration),
        entities_found
    ));
    YA_LL_FOREACH(YA_LL_NEXT(entities_found), dummy) {
        printf("Found: %d\n", YA_LL_DATA(dummy));
    }

    YA_RESULT_PRINTER(ya_ecs_component_destroy(
        ya_ecs_entity_array[entity[0]].component_index[0]
    ));
    YA_RESULT_PRINTER(ya_ecs_entity_destroy(entity[1]));
    // YA_RESULT_PRINTER(ya_ecs_entity_destroy(entity[0]));
    YA_RESULT_PRINTER(ya_ecs_system_run_all_systems());
    ya_uninit();
    return 0;

}
