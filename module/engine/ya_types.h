#pragma once
#include <stdint.h>
#include "./ecs/ya_ecs.h"


typedef struct ya_type_coord_st {
    float x;
    float y;
} ya_type_coord_t;
#define YA_TYPE_COORD_DEFAULT_VALUE \
    (ya_type_coord_t) { \
        .x = 0.0, \
        .y = 0.0  }

typedef struct ya_type_rect_st {
    float width;
    float height;
} ya_type_rect_t;
#define YA_TYPE_RECT_DEFAULT_VALUE \
    (ya_type_rect_t) { \
        .width  = 0, \
        .height = 0 }

typedef double ya_type_scale_t;
#define YA_TYPE_SCALE_CLAMP(__ya_type_scale_t) \
    (__ya_type_scale_t < (ya_type_scale_t)0.0 ? \
        (ya_type_scale_t)0.0 : \
            __ya_type_scale_t)
#define YA_TYPE_SCALE_DEFAULT_VALUE (ya_type_scale_t){1.0}
