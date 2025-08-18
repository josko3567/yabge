#include "../yabge.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ecs/ya_component.h"

YA_ECS_COMPONENT_REGISTER_VARIABLE(kewl_component);
YA_ECS_COMPONENT_REGISTER_VARIABLE(dup_component);
YA_ECS_COMPONENT_REGISTER_VARIABLE(pool_component);

/// LUA: Comp.
struct kewl_component_data { int i, j, k; };
/// LUA: Comp.
struct dup_component_data { int i, j, k, l, m, n, o, p, g, d, r; };
/// LUA: Comp.
struct pool_component_data { char hi; char pi; char *why; };

int
main()
{

    YA_ECS_COMPONENT_REGISTER_FINALIZE(
        kewl_component,
        "yabge",
        "kewl",
        struct kewl_component_data
    );

    YA_ECS_COMPONENT_REGISTER_FINALIZE(
        dup_component,
        "yabge",
        "dup1",
        struct dup_component_data
    );

    YA_ECS_COMPONENT_REGISTER_FINALIZE(
        pool_component,
        "yabge",
        "pool",
        struct pool_component_data
    );

    ya_ecs_init();

    ya_result_t result = ya_ecs_init();
    __builtin_dump_struct(&result, printf);

    struct ya_ecs_component_registry_st components[] = {
        ya_ecs_component_kewl_component_registration,
        ya_ecs_component_dup_component_registration,
        ya_ecs_component_pool_component_registration
    };

    size_t count = sizeof(components) / sizeof(struct ya_ecs_component_registry_st);

    ya_ecs_entity_t entity[] = {0,0,0};
    YA_RESULT_PRINTER(ya_ecs_entity_spawn(
        components,
        (void *[]){
            &(struct kewl_component_data){.i = 1, .j = 2, .k = 3},
            nullptr,
            nullptr
        },
        count,
        &entity[0]
    ));
    YA_RESULT_PRINTER(ya_ecs_entity_spawn(
        components, (void *[]){nullptr, nullptr, nullptr}, count, &entity[1]));
    YA_RESULT_PRINTER(ya_ecs_entity_spawn(
        components, (void *[]){nullptr, nullptr, nullptr}, count, &entity[2]));

    // __auto_type x = ya_ecs_entity_component_map[entity].component_index[1];
    // YA_RESULT_PRINTER(ya_ecs_entity_destroy(entity[2]));
    YA_RESULT_PRINTER(ya_ecs_entity_destroy(entity[2]));
    YA_RESULT_PRINTER(ya_ecs_entity_destroy(entity[0]));
    printf("");
    // YA_RESULT_PRINTER(ya_ecs_entity_destroy(entity[0]));



    // YA_RESULT_PRINTER(ya_ecs_component_destroy(x));


    // if(YA_RESULT_IS_OK(result)) {
    //     __builtin_dump_struct(&ya_ecs_entity_component_map[entity], printf);
    // }

    // for(
    //     int i = 0;
    //     i < ya_ecs_entity_component_map[entity].component_count;
    //     i++
    // ) {
    //     __auto_type component_index = ya_ecs_entity_component_map[entity].component_index[i];
    //     printf("name & space: %s:%s\n",
    //         ya_ecs_component_array[component_index].component_uid.name,
    //         ya_ecs_component_array[component_index].component_uid.namespace
    //     );
    //     __builtin_dump_struct(&ya_ecs_component_array[component_index], printf);
    //     if(
    //         ya_ecs_component_array[component_index].inner_component_uid
    //             == ya_ecs_component_dup_component_registration.inner_component_registy_uid
    //     ) {
    //         size_t size = ya_ecs_component_data_max_size(nullptr);
    //         __auto_type data = (struct dup_component_data*)(ya_ecs_component_data_array
    //                     + (size*component_index));
    //         __builtin_dump_struct(data, printf);
    //     }
    //     else if(
    //         ya_ecs_component_array[component_index].inner_component_uid
    //             == ya_ecs_component_kewl_component_registration.inner_component_registy_uid
    //     ) {
    //         size_t size = ya_ecs_component_data_max_size(nullptr);
    //         __auto_type data = (struct kewl_component_data*)(ya_ecs_component_data_array
    //             + (size*component_index));

    //         data->i = 15;
    //         data->j = 16;
    //         __builtin_dump_struct(data, printf);
    //     }
    // }
    return 0;

}
