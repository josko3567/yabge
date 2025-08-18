#pragma once
#include <string.h>
#include <stdlib.h>
#include <assert.h>

#define YA_LL_TYPE_NAME(_name) struct ya_ll_##_name##_st

#define YA_LL_NEXT(node) ((node)->next)
#define YA_LL_DATA(node) ((node)->data)
// You can delete _iter and next will still be accessable in this foreach...
#define YA_LL_FOREACH(head, _iter) \
    for ( \
        typeof(head) \
            _iter      = (head), \
            _iter_next = _iter ? YA_LL_NEXT(_iter) : nullptr; \
        _iter != nullptr; \
        _iter      = _iter_next, \
        _iter_next = _iter_next ? YA_LL_NEXT(_iter_next) : nullptr \
    )

#define YA_LL_DEFINE_TEMPLATE( \
    _name, \
    _data_structure \
) \
YA_LL_TYPE_NAME(_name) { \
    _data_structure data; \
    struct ya_ll_##_name##_st* next; \
}; \
YA_LL_TYPE_NAME(_name)* __ya_ll_##_name##_new(); \
void __ya_ll_##_name##_delete(YA_LL_TYPE_NAME(_name)* node); \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_spawn_node(_data_structure data); \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_spawn_and_append_after_node( \
    YA_LL_TYPE_NAME(_name) *node, \
    _data_structure data \
); \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_tail_from_head( \
    YA_LL_TYPE_NAME(_name)* head \
); \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_spawn_and_append_after_tail( \
    YA_LL_TYPE_NAME(_name) *head, \
    _data_structure data \
); \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_destroy_node( \
    YA_LL_TYPE_NAME(_name)* node, \
    YA_LL_TYPE_NAME(_name)* prev \
); \
void ya_ll_##_name##_destroy_head( \
    YA_LL_TYPE_NAME(_name)* head \
); \
void ya_ll_##_name##_destroy_list( \
    YA_LL_TYPE_NAME(_name)** head \
);

#define YA_LL_DEFINE_BODY( \
    _name, \
    _data_structure \
) \
YA_LL_TYPE_NAME(_name)* __ya_ll_##_name##_new() { \
    return (YA_LL_TYPE_NAME(_name)*) calloc(1, sizeof(YA_LL_TYPE_NAME(_name))); \
} \
void __ya_ll_##_name##_delete(YA_LL_TYPE_NAME(_name)* node) { \
    free(node); \
} \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_spawn_node(_data_structure data) { \
    YA_LL_TYPE_NAME(_name) *node = __ya_ll_##_name##_new(); \
    if(node == nullptr) return nullptr; \
    memcpy(&(YA_LL_DATA(node)), &data, sizeof(data)); \
    return node; \
} \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_spawn_and_append_after_node( \
    YA_LL_TYPE_NAME(_name) *node, \
    _data_structure data \
) { \
    assert(node != nullptr); \
    YA_LL_TYPE_NAME(_name) *created = ya_ll_##_name##_spawn_node(data); \
    if(created == nullptr) return nullptr; \
    YA_LL_NEXT(created) = YA_LL_NEXT(node);\
    YA_LL_NEXT(node)    = created; \
    return created; \
} \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_tail_from_head( \
    YA_LL_TYPE_NAME(_name)* head \
) { \
    YA_LL_TYPE_NAME(_name)* tail = nullptr; \
    YA_LL_FOREACH(head, dummy) { \
        if(YA_LL_NEXT(dummy) == nullptr) { \
            tail = dummy; \
            break; \
        } \
    } \
    return tail; \
} \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_spawn_and_append_after_tail( \
    YA_LL_TYPE_NAME(_name) *head, \
    _data_structure data \
) { \
    YA_LL_TYPE_NAME(_name) *tail = ya_ll_##_name##_tail_from_head(head); \
    if(tail == nullptr) return nullptr; \
    return ya_ll_##_name##_spawn_and_append_after_node(tail, data); \
} \
YA_LL_TYPE_NAME(_name)* ya_ll_##_name##_destroy_node( \
    YA_LL_TYPE_NAME(_name)* node, \
    YA_LL_TYPE_NAME(_name)* prev \
) { \
    assert(node != nullptr); \
    if(prev != nullptr) \
        YA_LL_NEXT(prev) = YA_LL_NEXT(node); \
    __ya_ll_##_name##_delete(node); \
    return prev ? YA_LL_NEXT(prev) : nullptr; \
} \
void ya_ll_##_name##_destroy_head( \
    YA_LL_TYPE_NAME(_name)* head \
) { \
    assert(head != nullptr); \
    __ya_ll_##_name##_delete(head); \
} \
void ya_ll_##_name##_destroy_list( \
    YA_LL_TYPE_NAME(_name)** head \
) { \
    assert(head != nullptr); \
    YA_LL_FOREACH((*head), dummy) { \
        __ya_ll_##_name##_delete(dummy); \
    } \
    *head = nullptr; \
}

#define YA_LL_DEFINE_FULL( \
    _name, \
    _data_structure \
) \
YA_LL_DEFINE_TEMPLATE(_name, _data_structure) \
YA_LL_DEFINE_BODY(_name, _data_structure) 



// #define YA_LL_NEW(type)    (type)calloc(1, sizeof(type))
// #define YA_LL_DELETE(node) free(node)

// #define YA_LL_SPAWN_NODE(type, _data) \
//     ({ \
//         type node = YA_LL_NEW(type); \
//         if(node != nullptr) { \
//             memcpy(&(YA_LL_DATA(node)), &data, sizeof(typeof(YA_LL_DATA(node)))); \
//         } \
//         node; \
//     })

// #define YA_LL_SPAWN_AND_APPEND_NODE(node, data) \
// ({ \
//     typeof(node) created = nullptr; \
//     if(node != nullptr) { \
//         created = YA_LL_SPAWN_NODE(typeof(node), data); \
//         if(created != nullptr) { \
//             if(YA_LL_NEXT(node) != nullptr) { \
//                 YA_LL_NEXT(created) = YA_LL_NEXT(node);\
//             }\
//             YA_LL_NEXT(node) = created; \
//         } \
//     } \
//     created; \
// })

// #define YA_LL_SPAWN_AND_APPEND_NODE_TO_END(head, data) \
// ({ \
//     typeof(head) node = nullptr; \
//     typeof(head) tail = nullptr; \
//     YA_LL_FOREACH(node, dummy) { \
//         if(YA_LL_NEXT(dummy) == nullptr) { \
//             tail = dummy; \
//             break; \
//         } \
//     }\
//     if(tail != nullptr) {\
//         node = YA_LL_SPAWN_AND_APPEND_NODE(tail, data); \
//     } \
//     node; \
// })

// #define YA_LL_DESTROY_NODE(node, prev) \
// ({ \
//     typeof(prev) _prev = nullptr; \
//     if(node != nullptr && prev != nullptr) { \
//         \
//     } \
// })
