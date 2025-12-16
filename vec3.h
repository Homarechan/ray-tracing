#pragma once

#include <math.h>
#include <stdio.h>

typedef struct {
        double x, y, z;
} Vec3;

static inline Vec3 vec3(double x, double y, double z) {
    Vec3 v = {x, y, z};
    return v;
}

static inline Vec3 v_add(Vec3 a, Vec3 b) {
    return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline Vec3 v_sub(Vec3 a, Vec3 b) {
    return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline Vec3 v_mul(Vec3 a, double s) {
    return vec3(a.x * s, a.y * s, a.z * s);
}

static inline double v_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Norm squared: ||a||^2
static inline double v_length_sq(Vec3 a) {
    return v_dot(a, a);
}

static inline double v_length(Vec3 a) {
    return sqrt(v_length_sq(a));
}

// a / ||a||
static inline Vec3 v_normalize(Vec3 a) {
    double len = v_length(a);
    return v_mul(a, 1.0 / (len == 0 ? 1.0 : len));
}

static inline Vec3 v_cross(Vec3 a, Vec3 b) {
    return vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

static inline void v_print(Vec3 a) {
    printf("(%.2f, %.2f, %.2f)\n", a.x, a.y, a.z);
}
