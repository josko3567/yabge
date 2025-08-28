/// ECS:
/// Just my thoughs might delete later :P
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
#include <stdatomic.h>

#include "../../common/ya_io.h"
#include "../../common/ya_result.h"
#include "../../common/ya_ll.h"

#include "../../xmva/ya_ecgen_template.h"

YA_ECGEN_TEMPLATE(
    ecs, ECS,
    MAX_ENTITIES_REACHED,
    MAX_COMPONENTS_REACHED,
    MAX_COMPONENTS_FOR_ENTITY_REACHED,
    MAX_STATES_REACHED,
    ECS_UNINITIALIZED,
    DUPLICATE_OR_NO_COMPONENT,
    EXCESS_INDEX_RELEASES,
    EXCESS_ECS_INITIALIZATION
)

#define YA_ECS_LOG_NAMESPACE_INFO    "YA_ECS_INFO"
#define YA_ECS_LOG_NAMESPACE_ERROR   "YA_ECS_ERROR"
#define YA_ECS_LOG_NAMESPACE_WARNING "YA_ECS_WARNING"
#define YA_ECS_LOG_NAMESPACE_TRACE   "YA_ECS_TRACE"

#define YA_ECS_GUID_WORD_BYTES (UINT64_WIDTH / 8)

// / A typedef integer that can hold the entire id part inside of itself.
#if   YA_ECS_GUID_WORD_BYTES == UINT8_WIDTH  / 8
    typedef uint8_t ya_ecs_component_id_word_t;
#elif YA_ECS_GUID_WORD_BYTES == UINT16_WIDTH / 8
    typedef uint16_t ya_ecs_component_id_word_t;
#elif YA_ECS_GUID_WORD_BYTES == UINT32_WIDTH / 8
    typedef uint32_t ya_ecs_component_id_word_t;
#elif YA_ECS_GUID_WORD_BYTES == UINT64_WIDTH / 8
    typedef uint64_t ya_ecs_component_id_word_t;
#else
#error "YA_ECS_COMPONENT_ID_WORD_BYTES did not conform to a value if 2^n or it was bigger than 8."
#endif

/** Customizable values. */
#define YA_ECS_MAX_ENTITIES_ALLOWED              1023 // 1023 allows component_index to be int16_t
#define YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED   32
#define YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS      64 // Positive values in the relative level index.
#define YA_ECS_MAX_SYSTEMS_PER_LEVEL_ALLOWED      128
#define YA_ECS_MAX_STATES_ALLOWED                  64
/** Customizable values end. */

#define YA_ECS_MAX_ENGINE_DEFINED_PREAMBLE_SYSTEM_LEVELS 32 // Negative values in the relative level index.
                                                              // These run before the user systems
#define YA_ECS_MAX_ENGINE_DEFINED_POSTAMBLE_SYSTEM_LEVELS 32 // These run after the user systems

////// Preamble and postamble engine system levels
////// ---
//////
////// Buncha macros to be able to find the proper
////// engine levels.

#define YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS \
    (YA_ECS_MAX_ENGINE_DEFINED_PREAMBLE_SYSTEM_LEVELS + \
        YA_ECS_MAX_ENGINE_DEFINED_POSTAMBLE_SYSTEM_LEVELS)

#define YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVELS_START (-1)

#define YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVELS_END \
    (-YA_ECS_MAX_ENGINE_DEFINED_PREAMBLE_SYSTEM_LEVELS)

#define YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVELS_START \
    ((YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVELS_END) + \
        (YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVELS_START))

#define YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVELS_END \
    (YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVELS_END + \
        (-YA_ECS_MAX_ENGINE_DEFINED_POSTAMBLE_SYSTEM_LEVELS))

#define YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVEL_FROM_UINT(__i_between_0_n_MAX_PREAMBLE) \
   (YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVELS_START - __i_between_0_n_MAX_PREAMBLE)

#define YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVEL_FROM_UINT(__i_between_0_n_MAX_POSTAMBLE) \
    (YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVELS_START - __i_between_0_n_MAX_POSTAMBLE)

#define YA_ECS_MAX_COMPONENTS_ALLOWED \
    (YA_ECS_MAX_ENTITIES_ALLOWED * YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED)
#define YA_ECS_MAX_SYSTEM_LEVELS \
    (YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS + YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS)
#define YA_ECS_MAX_SYSTEMS_ALLOWED \
    (YA_ECS_MAX_SYSTEM_LEVELS * YA_ECS_MAX_SYSTEMS_PER_LEVEL_ALLOWED)
#define YA_ECS_SYSTEM_INDEX_OFFSET \
    (YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS)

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

#if   YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS <= -INT8_MIN \
   && YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS   <=  INT8_MAX
   typedef int8_t  ya_ecs_relative_system_level_index_t;
   typedef uint8_t ya_ecs_user_system_level_index_t;
   typedef uint8_t ya_ecs_true_system_level_index_t;

#elif YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS <= -INT16_MIN \
   && YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS   <=  INT16_MAX
   typedef int16_t  ya_ecs_relative_system_level_index_t;
   typedef uint16_t ya_ecs_user_system_level_index_t;
   typedef uint16_t ya_ecs_true_system_level_index_t;

#elif YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS <= -INT32_MIN \
   && YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS   <=  INT32_MAX
    typedef int32_t  ya_ecs_relative_system_level_index_t;
    typedef uint32_t ya_ecs_user_system_level_index_t;
    typedef uint32_t ya_ecs_true_system_level_index_t;

#elif YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS <= -INT64_MIN \
   && YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS   <=  INT64_MAX
    typedef int64_t  ya_ecs_relative_system_level_index_t;
    typedef uint64_t ya_ecs_user_system_level_index_t;
    typedef uint64_t ya_ecs_true_system_level_index_t;

#else
#error YA_ECS_MAX_PREDEFINED_SYSTEM_LEVELS or YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS \
is to big! Cannot fit it within a signed integer.
#endif

/// The ECS Component index type, its typedef is calculated from YA_ECS_MAX_COMPONENTS_ALLOWED
#if   YA_ECS_MAX_STATES_ALLOWED <= INT8_MAX
    typedef int8_t  ya_ecs_state_index_t;
#elif YA_ECS_MAX_STATES_ALLOWED <= INT16_MAX
    typedef int16_t ya_ecs_state_index_t;
#elif YA_ECS_MAX_STATES_ALLOWED <= INT32_MAX
    typedef int32_t ya_ecs_state_index_t;
#elif YA_ECS_MAX_STATES_ALLOWED <= INT64_MAX
    typedef int64_t ya_ecs_state_index_t;
#else
#error YA_ECS_MAX_COMPONENTS_ALLOWED is to big! Cannot fit it within a signed integer.
#endif

////// Object:
////// ---
////// Referes to any Entity, Component or System that was spawned.

/// Universal ID used across objects to refer to its type.
/// We can use it for querying (Only used in Components & Systems.).
typedef uint32_t ya_ecs_object_type_uid_t;

/// Shared flags used across objects, mostly data to check if we
/// should return this object if we are querying for it.
/// (Only used in Entities and Components.)
struct ya_ecs_object_shared_flags {

    bool
        destroyed; // Raised when `ya_ecs_(entity/component)_destroy` is called
                   // on the object, the destruction of objects is postponed
                   // for when all user systems are finished running for
                   // data integrity sakes.
};

#define YA_ECS_OBJECT_IS_DESTROYED(__object_shared_flags) \
    (__object_shared_flags.destroyed == true)

////// Entities
////// ---
////// A set of components that are seen as a whole.

/// A entity entry in the entity array.
/// If you want to index the array please use a
/// `ya_ecs_entity_t` type.
struct ya_ecs_entity_entry_st {

    // A list of indexes into the component and component data array.
    ya_ecs_component_index_t
        component_index[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED];

    ya_ecs_component_per_entity_index_t
        component_count;

    struct ya_ecs_object_shared_flags
        flags;
};

////// Components
////// ---
////// A simple set of data.
////// What type of data it holds can be checked with its type UID.

/// The component data type, it's a `void*` simply
/// because the size of all component data is the largest
/// registered component data size.
typedef void* ya_ecs_component_data_t;

/// Cleans up component data upon destruction.
typedef ya_result_t (*ya_component_data_sweeper_function_t)(ya_ecs_component_data_t*);

/// A entry in the component array.
struct ya_ecs_component_entry_st {

    ya_ecs_entity_t
        entity; /// The entity index it is a part of.

    ya_ecs_object_type_uid_t
        type_uid;

    struct ya_ecs_object_shared_flags
        flags;

    ya_component_data_sweeper_function_t sweeper;
};

/// A Component registration, used to spawn new Components,
/// query for Entities with specific Components, etc...
struct ya_ecs_component_registration_st {

    size_t
        data_size; /// The size of the data held in the component data array.

    ya_ecs_object_type_uid_t
        type_uid;

    ya_component_data_sweeper_function_t sweeper;
};

/// Argument struct for nicer initialization arguments,
/// since we can give both the registration and the data together.
///
/// Example
/// ---
/// ```C
/// (struct ya_ecs_component_registry_and_data_ast) {
///     .registration = ya_ecs_user_component_foo_bar_registration,
///     // data is memcpy-ied, any pointers you give should be wholly owned
///     // by the component (and be allocated if you want to modifiy it).
///     .data = &(ya_ecs_user_component_data_foo_bar_st) {
///         .foo = 10,
///         .bar = "foo"
///     }
/// }
/// ```
struct ya_ecs_component_registry_and_data_ast {

    struct ya_ecs_component_registration_st
        registration;
    void
        *data;
};

#define YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(__stack_allocated_component_registry_and_data) \
    (sizeof(__stack_allocated_component_registry_and_data) / sizeof(__stack_allocated_component_registry_and_data[0]))

////// Component Registration Macros
////// ---
//////
////// To spawn/query for a component we need its registration.
////// (oi mate ya goot a loisense for dat kemponent?!?!?11)
//////
////// Engine registrations macros are used by the engine (duh) for
////// creating predefined components you can use.
////// (sprite component, audio component, etc...)
//////
////// User registrations macros are used by the user of the engine to
////// create their own components.
////// (health component, enemy component, etc...)
//////
////// Any registration are used for uhhh... whatever you want 👍
//////
////// Usage
////// ---
////// Usually you want the registrations to be global variables anyone can access.
//////
////// `YA_ECS_*_COMPONENT_REGISTRATION_CREATE_VARIABLE` creates the registration variable.
////// `YA_ECS_*_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER` creates a extern reference to
////// the variable (for headers).
////// `YA_ECS_*_COMPONENT_REGISTRATION_FINALIZE` completes the variable with all the relevant
////// data.

#define YA_ECS_ANY_COMPONENT_REGISTRATION_NAME(__component_space, __component_name) \
    ya_ecs_ ## __component_space ## _component_ ## __component_name ## _registration

#define YA_ECS_ANY_COMPONENT_REGISTRATION_CREATE_VARIABLE(__component_space, __component_name) \
    struct ya_ecs_component_registration_st YA_ECS_ANY_COMPONENT_REGISTRATION_NAME(__component_space, __component_name)

#define YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE(__component_name) \
    YA_ECS_ANY_COMPONENT_REGISTRATION_CREATE_VARIABLE(user, __component_name)

#define YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE( __component_name ) \
    YA_ECS_ANY_COMPONENT_REGISTRATION_CREATE_VARIABLE(engine, __component_name)


#define YA_ECS_ANY_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER(__component_space, __component_name) \
    extern YA_ECS_ANY_COMPONENT_REGISTRATION_CREATE_VARIABLE(__component_space, __component_name)

#define YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER(__component_name) \
    extern YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE(__component_name)

#define YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER(__component_name) \
    extern YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(__component_name)

/// Fills the registration variable with all the relevant data.
///
/// Warning
/// ---
/// This macro translates to runtime initializers and functions and must be ran
/// before the engine is initialized.
#define YA_ECS_ANY_COMPONENT_REGISTRATION_FINALIZE( \
    __component_space,    \
    __component_name,     \
    __data_struct,        \
    __sweeper_func        \
) \
    YA_ECS_ANY_COMPONENT_REGISTRATION_NAME(__component_space, __component_name) = \
        (struct ya_ecs_component_registration_st) \
        { \
            .type_uid  = ya_ecs_type_uid_reserver(), \
            .data_size = sizeof(__data_struct), \
            .sweeper   = __sweeper_func \
        }; \
    ya_ecs_component_data_max_size(&(size_t){sizeof(__data_struct)})

#define YA_ECS_USER_COMPONENT_REGISTRATION_FINALIZE( \
    __component_name, \
    __data_struct, \
    __sweeper_func \
) \
    YA_ECS_ANY_COMPONENT_REGISTRATION_FINALIZE(user, __component_name, __data_struct, __sweeper_func)

#define YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE( \
    __component_name, \
    __data_struct, \
    __sweeper_func \
) \
    YA_ECS_ANY_COMPONENT_REGISTRATION_FINALIZE(engine, __component_name, __data_struct, __sweeper_func)

////// System
////// ---
//////
////// A simple function that can query for data.

/// Function paramaters and return values a system must
/// conform to.
typedef ya_result_t (*ya_ecs_system_function_t)();

/// A system entry.
struct ya_ecs_system_st {

    ya_ecs_system_function_t
        function;

    // I don't know myself if this is really necessary since
    // all function pointers are unique (as long as we dont have)
    // duplicate systems.
    ya_ecs_object_type_uid_t
        type_uid;
};

/// Linked list of systems.
YA_LL_DEFINE_TEMPLATE(system_list, struct ya_ecs_system_st);

////// System Creation Macros
////// ---
//////
////// These can either create the system variable and optionaly
////// add it for you into a system level.

#define YA_ECS_ANY_SYSTEM_CREATE_NAME(__system_space, __system_name) \
    ya_ecs_ ## __system_space ## _system_ ## __system_name


#define YA_ECS_ANY_SYSTEM_CREATE_VARIABLE(__system_space, __system_name) \
    struct ya_ecs_system_st YA_ECS_ANY_SYSTEM_CREATE_NAME(__system_space, __system_name)

#define YA_ECS_USER_SYSTEM_CREATE_VARIABLE(__system_name) \
    YA_ECS_ANY_SYSTEM_CREATE_VARIABLE(user, __system_name)

#define YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(__system_name) \
    YA_ECS_ANY_SYSTEM_CREATE_VARIABLE(engine, __system_name)


#define YA_ECS_ANY_SYSTEM_CREATE_VARIABLE_HEADER(__system_space, __system_name) \
    extern YA_ECS_ANY_SYSTEM_CREATE_VARIABLE(__system_space, __system_name)

#define YA_ECS_USER_SYSTEM_CREATE_VARIABLE_HEADER(__system_name) \
    YA_ECS_ANY_SYSTEM_CREATE_VARIABLE_HEADER(user, __system_name)

#define YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE_HEADER(__system_name) \
    YA_ECS_ANY_SYSTEM_CREATE_VARIABLE_HEADER(engine, __system_name)


#define YA_ECS_ANY_SYSTEM_FINALIZE( \
    __system_space, \
    __system_name, \
    __function_pointer \
) \
    YA_ECS_ANY_SYSTEM_CREATE_NAME(__system_space, __system_name) = \
        (struct ya_ecs_system_st) \
        { \
            .function = __function_pointer, \
            .type_uid  = ya_ecs_type_uid_reserver() \
        }

#define YA_ECS_USER_SYSTEM_FINALIZE( \
    __system_name, \
    __function_pointer \
) \
    YA_ECS_ANY_SYSTEM_FINALIZE(user, __system_name, __function_pointer)

#define YA_ECS_USER_SYSTEM_FINALIZE_AND_ADD( \
    __system_name, \
    __function_pointer, \
    __user_system_level \
) \
    ({ \
    YA_ECS_USER_SYSTEM_FINALIZE(__system_name, __function_pointer); \
    ya_ecs_system_add_to_user_level( \
         YA_ECS_ANY_SYSTEM_CREATE_NAME(user, __system_name), __user_system_level); \
    })

#define YA_ECS_ENGINE_SYSTEM_FINALIZE( \
    __system_name, \
    __function_pointer \
) \
    YA_ECS_ANY_SYSTEM_FINALIZE(engine, __system_name, __function_pointer)

#define YA_ECS_ENGINE_SYSTEM_FINALIZE_AND_ADD( \
    __system_name, \
    __function_pointer, \
    __relative_system_level \
) \
    ({ \
    YA_ECS_ENGINE_SYSTEM_FINALIZE(__system_name, __function_pointer); \
    ya_ecs_system_add_to_relative_level( \
            YA_ECS_ANY_SYSTEM_CREATE_NAME(engine, __system_name), __relative_system_level); \
    })

////// State
////// ---
//////
////// States are simple atomic data types that can be accessed from
////// and any component thread safe.

enum ya_ecs_state_type_en {
    YA_ECS_STATE_TYPE_I64,
    YA_ECS_STATE_TYPE_F64
};

typedef int64_t ya_ecs_state_value_i64_t;
typedef double  ya_ecs_state_value_f64_t;

union ya_ecs_state_value_un {
    ya_ecs_state_value_i64_t i64;
    ya_ecs_state_value_f64_t f64;
};

struct ya_ecs_state_st {

    enum ya_ecs_state_type_en
        type;

    _Atomic union ya_ecs_state_value_un
        value;

    ya_ecs_object_type_uid_t
        type_uid;
};

////// State Registration
////// ---

#define YA_ECS_ANY_STATE_REGISTRATION_NAME(__state_space, __state_name) \
    ya_ecs_ ## __state_space ## _state_ ## __state_name ## _registration


#define YA_ECS_ANY_STATE_REGISTRATION_VARIABLE(__state_space, __state_name) \
    struct ya_ecs_state_st YA_ECS_ANY_STATE_REGISTRATION_NAME(__state_space, __state_name)

#define YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE(__state_name) \
    YA_ECS_ANY_STATE_REGISTRATION_VARIABLE(engine, __state_name)

#define YA_ECS_USER_STATE_REGISTRATION_VARIABLE(__state_name) \
    YA_ECS_ANY_STATE_REGISTRATION_VARIABLE(user, __state_name)


#define YA_ECS_ANY_STATE_REGISTRATION_VARIABLE_HEADER(__state_space, __state_name) \
    extern YA_ECS_ANY_STATE_REGISTRATION_VARIABLE(__state_space, __state_name)

#define YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE_HEADER(__state_name) \
    YA_ECS_ANY_STATE_REGISTRATION_VARIABLE_HEADER(engine, __state_name)

#define YA_ECS_USER_STATE_REGISTRATION_VARIABLE_HEADER(__state_name) \
    YA_ECS_ANY_STATE_REGISTRATION_VARIABLE_HEADER(user, __state_name)


#define YA_ECS_ANY_STATE_REGISTRATION_FINALIZE(__state_space, __state_name, __type, __initial_value) \
    YA_ECS_ANY_STATE_REGISTRATION_NAME(__state_space, __state_name) = (struct ya_ecs_state_st) { \
        .type = __type, \
        .type_uid = ya_ecs_type_uid_reserver() \
    }; \
    atomic_init(&YA_ECS_ANY_STATE_REGISTRATION_NAME(__state_space, __state_name).value, __initial_value)

#define YA_ECS_ENGINE_STATE_REGISTRATION_FINALIZE(__state_name, __type, __initial_value) \
    YA_ECS_ANY_STATE_REGISTRATION_FINALIZE(engine, __state_name, __type, __initial_value)

#define YA_ECS_USER_STATE_REGISTRATION_FINALIZE(__state_name, __type, __initial_value) \
    YA_ECS_ANY_STATE_REGISTRATION_FINALIZE(user, __state_name, __type, __initial_value)


#define YA_ECS_ANY_STATE_REGISTRATION_FINALIZE_AND_ADD(__state_space, __state_name, __type, __initial_value) \
    ({ \
        YA_ECS_ANY_STATE_REGISTRATION_FINALIZE(__state_space, __state_name, __type, __initial_value); \
        ya_ecs_state_add(YA_ECS_ANY_STATE_REGISTRATION_NAME(__state_space, __state_name)); \
    })

#define YA_ECS_ENGINE_STATE_REGISTRATION_FINALIZE_AND_ADD(__state_name, __type, __initial_value) \
    YA_ECS_ANY_STATE_REGISTRATION_FINALIZE_AND_ADD(engine, __state_name, __type, __initial_value)

#define YA_ECS_USER_STATE_REGISTRATION_FINALIZE_AND_ADD(__state_name, __type, __initial_value) \
    YA_ECS_ANY_STATE_REGISTRATION_FINALIZE_AND_ADD(user, __state_name, __type, __initial_value)

////// Object Destruction Queue
////// ---
//////
////// Because systems can run in parallel, deleting objects directly can
////// cause other objects to be moved around which causes problems with
////// data integrity.
//////
////// This is why we create a Destruction Queue for each object type
////// (components & entities).
//////
////// This queue will be listed trough and have every object be destroyed
////// after all user systems run (aka. at the beginning of the next frame).
//////
////// The object.flags.destroyed flag will be set so that future queries ignore
////// the object.

YA_LL_DEFINE_TEMPLATE(entity_destroy_queue,    ya_ecs_entity_t)
YA_LL_DEFINE_TEMPLATE(component_destroy_queue, ya_ecs_component_index_t);

extern struct ya_ll_entity_destroy_queue_st    *ya_ecs_entity_destroy_queue;
extern struct ya_ll_component_destroy_queue_st *ya_ecs_component_destroy_queue;

////// Current Scene Data
////// ---
//////
////// Data for all entities, components and systems is here.
//////
////// TODO: Later I want to swap around this data, and have
//////       a scene system, currently as long as we have some
//////       state data not having scenes is okay.

extern struct ya_ecs_entity_entry_st
ya_ecs_entity_array[YA_ECS_MAX_ENTITIES_ALLOWED];

extern struct ya_ecs_component_entry_st
ya_ecs_component_array[YA_ECS_MAX_COMPONENTS_ALLOWED];

/// Initialized from ya_ecs_init() aka. ya_ecs_init_components();
///
/// Before running `ya_ecs_init()` you must register all components
/// you want to use, then this array is allocated with the size of
/// each member being the biggest register component data size.
/// (this is returned by `ya_ecs_component_data_max_size()`)
///
/// Indexing
/// ---
/// This array follows the structure of the component array, meaning
/// that if we have a index `i`
extern ya_ecs_component_data_t
ya_ecs_component_data_array;

extern struct ya_ll_system_list_st *
ya_ecs_system_levels[YA_ECS_MAX_SYSTEM_LEVELS];

extern struct ya_ecs_state_st
ya_ecs_state_array[YA_ECS_MAX_STATES_ALLOWED];

extern _Atomic ya_ecs_entity_t ya_ecs_entity_array_filled;
extern _Atomic ya_ecs_component_index_t ya_ecs_component_and_component_data_array_filled;

////// ECS Object Access Functions:
////// ---
//////
////// Twas getting annoying to write these down by hand

#define YA_ECS_ENTITY_ENTRY_FROM_INDEX(__entity_index) \
    (ya_ecs_entity_array[__entity_index])

#define YA_ECS_ENTITY_ENTRY_POINTER_FROM_INDEX(__entity_index) \
    (&YA_ECS_ENTITY_ENTRY_FROM_INDEX(__entity_index))

#define YA_ECS_COMPONENT_ENTRY_FROM_COMPONENT_INDEX(__component_index) \
    (ya_ecs_component_array[__component_index])

#define YA_ECS_COMPONENT_ENTRY_POINTER_FROM_COMPONENT_INDEX(__component_index) \
    (&YA_ECS_COMPONENT_ENTRY_POINTER_FROM_COMPONENT_INDEX(__component_index))

#define YA_ECS_COMPONENT_DATA_FROM_COMPONENT_INDEX(__component_index, __data_type) \
    ({ \
        size_t step = ya_ecs_component_data_max_size(nullptr); \
        *((__data_type*)(ya_ecs_component_data_array + (step * __component_index))); \
    })

#define YA_ECS_COMPONENT_DATA_POINTER_FROM_COMPONENT_INDEX(__component_index, __data_type) \
    ({ \
        size_t step = ya_ecs_component_data_max_size(nullptr); \
        (__data_type*)(ya_ecs_component_data_array + (step * __component_index)); \
    })

#define YA_ECS_COMPONENT_INDEX_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index) \
    (ya_ecs_entity_array[__entity_index].component_index[__component_per_entity_index])

#define YA_ECS_COMPONENT_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index) \
    (ya_ecs_component_array[YA_ECS_COMPONENT_INDEX_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index)])

#define YA_ECS_COMPONENT_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index) \
    (&YA_ECS_COMPONENT_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index))

#define YA_ECS_COMPONENT_DATA_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index, __data_type) \
    ({ \
        size_t step = ya_ecs_component_data_max_size(nullptr); \
        *((__data_type*)(ya_ecs_component_data_array + \
            (step * YA_ECS_COMPONENT_INDEX_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index)))); \
    })

#define YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index, __data_type) \
    ({ \
        size_t step = ya_ecs_component_data_max_size(nullptr); \
        (__data_type*)(ya_ecs_component_data_array + \
            (step * YA_ECS_COMPONENT_INDEX_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(__entity_index, __component_per_entity_index))); \
    })



[[nodiscard]]
ya_ecs_object_type_uid_t
ya_ecs_type_uid_reserver();

/// If i_size is not nullptr, it attempts to set the size and then return it.
/// If the i_size was smaller than the previous max size, we don't set it and return
/// max size.
/// If its nullptr just returns max size.
size_t
ya_ecs_component_data_max_size(
    YA_IN size_t *i_size
);

////// ACTIONS
////// ---

[[nodiscard]]
ya_result_t
ya_ecs_entity_spawn_action(
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count,
    YA_OUT ya_ecs_entity_t *o0_entity
);

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy_action(
    YA_IN ya_ecs_entity_t i_entity
);

[[nodiscard]]
ya_result_t
ya_ecs_component_spawn_for_entity_action(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data,
    YA_OUT ya_ecs_component_index_t *o0_component_index
);

[[nodiscard]]
ya_result_t
ya_ecs_component_destroy_action(
    YA_IN ya_ecs_component_index_t i_component_index
);

////// ON_START_OF_FRAME
////// ---

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy_on_start_of_frame(
    YA_IN ya_ecs_entity_t i_entity
);

[[nodiscard]]
ya_result_t
ya_ecs_component_destroy_on_start_of_frame(
    YA_IN ya_ecs_component_index_t i_component
);

////// SPAWNERS/DESTROYERS
////// ---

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
    YA_IN ya_ecs_component_index_t i_component
);


////// SYSTEM
////// ---

[[nodiscard]]
ya_result_t
ya_ecs_system_add_to_user_level(
    YA_IN struct ya_ecs_system_st i_system,
    YA_IN ya_ecs_user_system_level_index_t i_user_level_index
);


[[nodiscard]]
ya_result_t
ya_ecs_system_add_to_relative_level(
    YA_IN struct ya_ecs_system_st i_system,
    YA_IN ya_ecs_relative_system_level_index_t i_relative_level_index
);

[[nodiscard]]
ya_result_t
ya_ecs_system_remove_on_user_level(
    YA_IN ya_ecs_object_type_uid_t i_system_type_uid,
    YA_IN ya_ecs_user_system_level_index_t i_user_level_index
);

[[nodiscard]]
ya_result_t
ya_ecs_system_remove_on_relative_level(
    YA_IN ya_ecs_object_type_uid_t i_system_type_uid,
    YA_IN ya_ecs_relative_system_level_index_t i_relative_level_index
);

////// STATE
////// ---

[[nodiscard]]
ya_result_t
ya_ecs_state_add(
    YA_IN struct ya_ecs_state_st i_state
);

[[nodiscard]]
ya_result_t
ya_ecs_state_remove(
    YA_IN struct ya_ecs_state_st i_state
);

////// OTHER
////// ---

[[nodiscard]]
ya_result_t
ya_ecs_system_run_all_systems();

bool
ya_ecs_is_initialized();

ya_result_t
ya_ecs_init();

ya_result_t
ya_ecs_post_init();

void
ya_ecs_pre_init();
