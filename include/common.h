#ifndef DOD_COMMON_H
#define DOD_COMMON_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* Configuration constants */
#define DOD_DEFAULT_ENTITY_COUNT  1000000
#define DOD_BENCHMARK_ITERATIONS  100
#define DOD_WARMUP_ITERATIONS     10
#define DOD_SIMD_WIDTH            8
#define DOD_CACHE_LINE_SIZE       64
#define DOD_NAME_MAX_LEN          32

/* Type aliases */
typedef uint64_t EntityId;
typedef uint32_t Flags;

/* Simple 3D vector */
typedef struct {
    float x, y, z;
} Vec3;

/* Inline vector operations */
static inline Vec3 vec3_add(Vec3 a, Vec3 b) {
    return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

static inline Vec3 vec3_scale(Vec3 v, float s) {
    return (Vec3){v.x * s, v.y * s, v.z * s};
}

static inline float vec3_length_sq(Vec3 v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

/* Utility macros */
#define DOD_MIN(a, b) ((a) < (b) ? (a) : (b))
#define DOD_MAX(a, b) ((a) > (b) ? (a) : (b))
#define DOD_CLAMP(x, lo, hi) DOD_MIN(DOD_MAX(x, lo), hi)

#endif /* DOD_COMMON_H */