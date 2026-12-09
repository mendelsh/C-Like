/* Module hmod (c-like) for C code: its types, its public functions
   and variables (not the static ones). Made by clc -emit-h; don't edit. */
#ifndef CL_MODULE_HMOD_H
#define CL_MODULE_HMOD_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>
#if !defined(thread_local) && (!defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L)
#if defined(_MSC_VER) && !defined(__clang__)
#define thread_local __declspec(thread)
#else
#define thread_local _Thread_local
#endif
#endif

#include <stdint.h>
#define cl_module_hmod_HMOD_MAX 4

#ifdef __cplusplus
extern "C" {
#endif

typedef struct cl_module_hmod_pair cl_module_hmod_pair;
typedef struct cl_module_hmod_box__int cl_module_hmod_box__int;

typedef uint32_t cl_module_hmod_word;
struct cl_module_hmod_pair { cl_module_hmod_word a, b; };
enum cl_module_hmod_mode { cl_module_hmod_OFF, cl_module_hmod_ON }; typedef enum cl_module_hmod_mode cl_module_hmod_mode;
#ifndef cl_module_hmod_box__int_DEFINED
#define cl_module_hmod_box__int_DEFINED
struct cl_module_hmod_box__int { int items[4]; int count; };
#endif
cl_module_hmod_pair cl_module_hmod_make(cl_module_hmod_word a, cl_module_hmod_word b);
void cl_module_hmod_put__int(cl_module_hmod_box__int *b, int x);
int cl_module_hmod_fill(cl_module_hmod_box__int *b);
extern int cl_module_hmod_made;

#ifdef __cplusplus
}
#endif

#endif
