// A normal C header: clc reads it to learn its types.
#ifndef GEOM_H
#define GEOM_H

#include "util.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct vec {
    real x, y;                  // real comes from util.h
} vec;

typedef unsigned short small_id;

vec vec_add(vec a, vec b);
real vec_len2(vec v);
extern int vec_count;
enum axis { AXIS_X, AXIS_Y };

#ifdef __cplusplus
}
#endif

#endif
