/// ECS:
/// First and foremost
/// A entity is just and id
/// The entity points to a item in the array that contains components.
/// A system runs on top of these entities and components and does stuff (wow)
///
/// How our ECS will work is there will be three arrays.
/// entity_component relations array, component id and data index array and component data array.
///
/// Entities when spawned will be placed inside the entity_component relations array.
/// All of the components will be placed inside of the component id and data index array,
/// the indexes will point to a pointer in the component data array.
///
/// Since this isn't c++, we got no classes and no objects. Therefore, we have to make
/// our own "objects" but not really.
/// We will register components that are defined in code, so we can figure out the max
/// component data size so we can initialize the component data array.

#pragma once
#include <stdint.h>
#include <limits.h>
#include "../../common/ya_io.h"
#include "../../common/ya_result.h"
#include "../../common/ya_ll.h"
#include "../../xmva/ya_ecgen_template.h"

YA_ECGEN_TEMPLATE(
    ecs, ECS,
    MAX_ENTITIES_REACHED,
    MAX_COMPONENTS_REACHED,
    MAX_COMPONENTS_FOR_ENTITY_REACHED,
    ECS_UNINITIALIZED,
    DUPLICATE_OR_NO_COMPONENT,
    EXCESS_INDEX_RELEASES,
    EXCESS_ECS_INITIALIZATION
)

#define YA_ECS_COMPONENT_YABGE_NAMESPACE "yabge"

#define YA_ECS_COMPONENT_ID_WORD_BYTES (UINT64_WIDTH / 8)

// / A typedef integer that can hold the entire id part inside of itself.
#if   YA_ECS_COMPONENT_ID_WORD_BYTES == UINT8_WIDTH  / 8
    typedef uint8_t ya_ecs_component_id_word_t;
#elif YA_ECS_COMPONENT_ID_WORD_BYTES == UINT16_WIDTH / 8
    typedef uint16_t ya_ecs_component_id_word_t;
#elif YA_ECS_COMPONENT_ID_WORD_BYTES == UINT32_WIDTH / 8
    typedef uint32_t ya_ecs_component_id_word_t;
#elif YA_ECS_COMPONENT_ID_WORD_BYTES == UINT64_WIDTH / 8
    typedef uint64_t ya_ecs_component_id_word_t;
#else
#error "YA_ECS_COMPONENT_ID_WORD_BYTES did not conform to a value if 2^n or it was bigger than 8."
#endif

/** Customizable values. */
#define YA_ECS_MAX_ENTITIES_ALLOWED              1023 // 1023 allows component_index to be int16_t
#define YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED   32
#define YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS    64 // Negative values in the index.
#define YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS      64 // Positive values in the index.
#define YA_ECS_MAX_SYSTEMS_PER_LEVEL_ALLOWED      128
/** Customizable values end. */

#define YA_ECS_MAX_COMPONENTS_ALLOWED \
    (YA_ECS_MAX_ENTITIES_ALLOWED * YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED)
#define YA_ECS_MAX_SYSTEM_LEVELS \
    (YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS + YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS)
#define YA_ECS_MAX_SYSTEMS_ALLOWED \
    (YA_ECS_MAX_SYSTEM_LEVELS * YA_ECS_MAX_SYSTEMS_PER_LEVEL_ALLOWED)
#define YA_ECS_SYSTEM_INDEX_OFFSET \
    YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS


#define YA_ECS_ENTITY_UNSET_VALUE          -1
#define YA_ECS_COMPONENT_INDEX_UNSET_VALUE -1
#define YA_ECS_COMMON_UNSET_VALUE           0

/// The ECS entity type, its typedef is calculated from YA_ECS_MAX_ENTITIES_ALLOWED
#if   YA_ECS_MAX_ENTITIES_ALLOWED <= INT8_MAX
    typedef int8_t ya_ecs_entity_t;
#elif YA_ECS_MAX_ENTITIES_ALLOWED <= INT16_MAX
    typedef int16_t ya_ecs_entity_t;
#elif YA_ECS_MAX_ENTITIES_ALLOWED <= INT32_MAX
    typedef int32_t ya_ecs_entity_t;
#elif YA_ECS_MAX_ENTITIES_ALLOWED <= INT64_MAX
    typedef int64_t ya_ecs_entity_t;
#else
#error YA_ECS_MAX_ENTITIES_ALLOWED is to big! Cannot fit it within a signed integer.
#endif

/// The ECS Component index type, its typedef is calculated from YA_ECS_MAX_COMPONENTS_ALLOWED
#if   YA_ECS_MAX_COMPONENTS_ALLOWED <= INT8_MAX
    typedef int8_t ya_ecs_component_index_t;
#elif YA_ECS_MAX_COMPONENTS_ALLOWED <= INT16_MAX
    typedef int16_t ya_ecs_component_index_t;
#elif YA_ECS_MAX_COMPONENTS_ALLOWED <= INT32_MAX
    typedef int32_t ya_ecs_component_index_t;
#elif YA_ECS_MAX_COMPONENTS_ALLOWED <= INT64_MAX
    typedef int64_t ya_ecs_component_index_t;
#else
#error YA_ECS_MAX_COMPONENTS_ALLOWED is to big! Cannot fit it within a signed integer.
#endif

/// The ECS Component index type, its typedef is calculated from YA_ECS_MAX_COMPONENTS_ALLOWED
#if   YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED <= INT8_MAX
    typedef int8_t ya_ecs_component_per_entity_index_t;
#elif YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED <= INT16_MAX
    typedef int16_t ya_ecs_component_per_entity_index_t;
#elif YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED <= INT32_MAX
    typedef int32_t ya_ecs_component_per_entity_index_t;
#elif YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED <= INT64_MAX
    typedef int64_t ya_ecs_component_per_entity_index_t;
#else
#error YA_ECS_MAX_COMPONENTS_ALLOWED is to big! Cannot fit it within a signed integer.
#endif

#if   YA_ECS_MAX_PREDEFINED_SYSTEM_LEVELS   <= -INT8_MIN \
   && YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS <=  INT8_MAX
   typedef int8_t  ya_ecs_system_level_index_t;
   typedef uint8_t ya_ecs_user_system_level_index_t;
   typedef uint8_t ya_ecs_true_system_level_index_t;

#elif YA_ECS_MAX_PREDEFINED_SYSTEM_LEVELS   <= -INT16_MIN \
   && YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS <=  INT16_MAX
   typedef int16_t  ya_ecs_system_level_index_t;
   typedef uint16_t ya_ecs_user_system_level_index_t;
   typedef uint16_t ya_ecs_true_system_level_index_t;

#elif YA_ECS_MAX_PREDEFINED_SYSTEM_LEVELS   <= -INT32_MIN \
   && YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS <=  INT32_MAX
    typedef int32_t  ya_ecs_system_level_index_t;
    typedef uint32_t ya_ecs_user_system_level_index_t;
    typedef uint32_t ya_ecs_true_system_level_index_t;

#elif YA_ECS_MAX_PREDEFINED_SYSTEM_LEVELS   <= -INT64_MIN \
   && YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS <=  INT64_MAX
    typedef int64_t  ya_ecs_system_level_index_t;
    typedef uint64_t ya_ecs_user_system_level_index_t;
    typedef uint64_t ya_ecs_true_system_level_index_t;

#else
#error YA_ECS_MAX_PREDEFINED_SYSTEM_LEVELS or YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS \
is to big! Cannot fit it within a signed integer.
#endif

// Universal ID for C only.
typedef uint32_t ya_ecs_cuid_t;

// Global Universal ID usable anywhere (for Lua).
struct ya_ecs_guid_st {
    char namespace[YA_ECS_COMPONENT_ID_WORD_BYTES];
    char      name[YA_ECS_COMPONENT_ID_WORD_BYTES];
};

// Registration GUID, pointer to rodata.
struct ya_ecs_registry_guid_st {
    char *namespace;
    char      *name;
};

/// On initialization we set every value to 0, so id values should be three zeros.
#define YA_ECS_COMPONENT_ID_WORD_EMPTY_VALUE 0

/// A component, data points to a entry in the component data table.

struct ya_ecs_entity_component_map_st {
    ya_ecs_component_index_t            component_index[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED];
    ya_ecs_component_per_entity_index_t component_count;
};

struct ya_ecs_component_st {
    ya_ecs_entity_t       entity;
    ya_ecs_cuid_t         inner_component_uid; // Inner quick UID we can use.
    struct ya_ecs_guid_st global_component_uid; // Global UID we can use with Lua.
};

struct ya_ecs_component_registry_st {
    size_t                         data_size;
    ya_ecs_cuid_t                  inner_component_uid;
    struct ya_ecs_registry_guid_st global_component_uid;
};

struct ya_ecs_component_registry_and_data_ast {
    struct ya_ecs_component_registry_st registration;
    void *data;
};

typedef void* ya_ecs_component_data_t;

typedef ya_result_t (*ya_ecs_system_function_t)();

struct ya_ecs_system_st {
    ya_ecs_system_function_t  function;
    ya_ecs_cuid_t             inner_system_uid;
    struct ya_ecs_guid_st     global_system_uid;

    struct ya_ecs_guid_st run_before_system_guid[YA_ECS_MAX_SYSTEMS_PER_LEVEL_ALLOWED/2];
    struct ya_ecs_guid_st run_after_system_guid[YA_ECS_MAX_SYSTEMS_PER_LEVEL_ALLOWED/2];
};

YA_LL_DEFINE_TEMPLATE(system_list, struct ya_ecs_system_st);

extern struct ya_ll_system_list_st *
ya_ecs_system_levels[YA_ECS_MAX_SYSTEM_LEVELS];

#define YA_ECS_SYSTEM_REGISTER_VARIABLE( \
    system_name \
) \
    struct ya_ecs_system_registry_st ya_ecs_system_ ## system_name ## _registration

#define YA_ECS_SYSTEM_REGISTER_VARIABLE_EXTERN( \
    system_name \
) \
    extern YA_ECS_SYSTEM_REGISTER_VARIABLE(system_name)

/// TODO: Long ahh macro maybe shifting finalizers into functions would
/// be more logical? + we need a way to register systems and components
/// for Lua. I still cant think of a good way to do this, since writing
/// from a Lua table into a C struct isn't particularly plausable with
/// one function call.
#define YA_ECS_SYSTEM_REGISTER_FINALIZE( \
    system_name, \
    _namespace, \
    _name, \
    _function_pointer, \
    _level, \
    _run_before_guids, \
    _run_before_guids_count, \
    _run_after_guids, \
    _run_after_guids_count \
) \
    static_assert( \
        _namespace != nullptr && \
        sizeof(_namespace) != 1 && \
        sizeof(_namespace) <= YA_ECS_COMPONENT_ID_WORD_BYTES \
        && \
        _name != nullptr && \
        sizeof(_name) != 1 && \
        sizeof(_name) <= YA_ECS_COMPONENT_ID_WORD_BYTES \
        && \
        _function_pointer != nullptr && \
        _run_before_guids != nullptr && \
        _run_after_guids  != nullptr \
    ); \
    ya_ecs_system_ ## system_name ## _registration = { \
        .data = { \
            .function = _function_pointer, \
            .inner_system_uid = ya_ecs_uid_reserver(), \
            .global_system_uid = { \
                .namespace = {0}\
                .name = {0}\
            } \
        }, \
        .run_before_system_guid = {0}, \
        .run_afetr_system_guid = {0} \
    }; \
    memcpy( \
        ya_ecs_system_ ## system_name ## _registration.data.global_system_uid.namespace, \
        _namespace, \
        sizeof(_namespace) \
    ); \
    memcpy( \
        ya_ecs_system_ ## system_name ## _registration.data.global_system_uid.name, \
        _name, \
        sizeof(_namespace) \
    ); \
    if(_run_before_guids_count > 0) \
        memcpy( \
            ya_ecs_system_ ## system_name ## _registration.run_before_system_guid, \
            _run_before_guids, \
            sizeof(struct ya_ecs_guid_st) * _run_before_guids_count \
        ); \
    if(_run_after_guids_count > 0) \
        memcpy( \
            ya_ecs_system_ ## system_name ## _registration.run_after_system_guid, \
            _run_after_guids, \
            sizeof(struct ya_ecs_guid_st) * _run_after_guids_count \
        )

/// Accepts only literals for namespace & name.
#define YA_ECS_COMPONENT_REGISTER_VARIABLE( \
    component_name \
) \
    struct ya_ecs_component_registry_st ya_ecs_component_ ## component_name ## _registration

#define YA_ECS_COMPONENT_REGISTER_VARIABLE_EXTERN( \
    component_name \
) \
    extern YA_ECS_COMPONENT_REGISTER_VARIABLE(component_name)

#define YA_ECS_COMPONENT_REGISTER_FINALIZE( \
    component_name,     \
    _namespace,         \
    _name,              \
    _data_struct        \
) \
    static_assert( \
        _namespace != nullptr && \
        sizeof(_namespace) != 1 && \
        sizeof(_namespace) <= YA_ECS_COMPONENT_ID_WORD_BYTES \
        && \
        _name != nullptr && \
        sizeof(_name) != 1 && \
        sizeof(_name) <= YA_ECS_COMPONENT_ID_WORD_BYTES \
    ); \
    ya_ecs_component_ ## component_name ## _registration = \
        (struct ya_ecs_component_registry_st){ \
            .inner_component_uid = ya_ecs_cuid_reserver(), \
            .global_component_uid = { \
                .namespace = _namespace, \
                .name      = _name \
            }, \
            .data_size = sizeof(_data_struct) \
        }; \
    ya_ecs_component_data_max_size(&(size_t){sizeof(_data_struct)})

extern struct ya_ecs_entity_component_map_st
ya_ecs_entity_component_map[YA_ECS_MAX_ENTITIES_ALLOWED];

extern struct ya_ecs_component_st
ya_ecs_component_array[YA_ECS_MAX_COMPONENTS_ALLOWED];

/// Initialized from ya_ecs_init() aka. ya_ecs_init_components();
extern ya_ecs_component_data_t
ya_ecs_component_data_array;

// extern ya_ecs_system_t
// ya_ecs_system_array

ya_ecs_cuid_t
ya_ecs_cuid_reserver();

[[nodiscard]]
ya_result_t
ya_ecs_entity_spawn(
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count,
    YA_OUT ya_ecs_entity_t *o0_entity
);

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy(
    YA_IN ya_ecs_entity_t i_entity
);

[[nodiscard]]
ya_result_t
ya_ecs_component_spawn_for_entity(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data,
    YA_OUT ya_ecs_component_index_t *o0_component_index
);

[[nodiscard]]
ya_result_t
ya_ecs_component_destroy(
    YA_IN ya_ecs_component_index_t i_component_index
);

/// If i_size is not nullptr, it attempts to set the size and then return it.
/// If the i_size was smaller than the previous max size, we don't set it and return
/// max size.
/// If its nullptr just returns max size.
size_t
ya_ecs_component_data_max_size(
    YA_IN size_t *i_size
);

[[nodiscard]]
ya_result_t
ya_ecs_entity_spawn_on_start_of_frame(
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count
);

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy_on_start_of_frame(
    YA_IN ya_ecs_entity_t i_entity
);

bool
ya_ecs_is_initialized();

ya_result_t
ya_ecs_init();
