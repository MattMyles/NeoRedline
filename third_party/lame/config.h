/* Hand-written build configuration for the bundled LAME 3.100 encoder (replaces the autotools config.h). */
#ifndef NR_LAME_CONFIG_H
#define NR_LAME_CONFIG_H

#define PACKAGE "lame"
#define STDC_HEADERS 1
#define HAVE_ERRNO_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STRCHR 1
#define HAVE_MEMCPY 1
#define USE_FAST_LOG 1
#define LAME_LIBRARY_BUILD 1

#define SIZEOF_DOUBLE 8
#define SIZEOF_FLOAT 4
#define SIZEOF_INT 4
#define SIZEOF_SHORT 2
#define SIZEOF_UNSIGNED_INT 4
#define SIZEOF_UNSIGNED_SHORT 2

#include <stdint.h>

typedef long double ieee854_float80_t;
typedef double      ieee754_float64_t;
typedef float       ieee754_float32_t;

#ifdef _MSC_VER
#pragma warning (disable : 4305)
#endif

#endif
