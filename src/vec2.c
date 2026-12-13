#include "vec2.h"
#include <math.h>

vec2_t vec2_create(float x, float y) {
    vec2_t v = {x, y};
    return v;
}

vec2_t vec2_add(vec2_t a, vec2_t b) {
    return vec2_create(a.x + b.x, a.y + b.y);
}

vec2_t vec2_sub(vec2_t a, vec2_t b) {
    return vec2_create(a.x - b.x, a.y - b.y);
}

vec2_t vec2_scale(vec2_t v, float s) {
    return vec2_create(v.x * s, v.y * s);
}

float vec2_dot(vec2_t a, vec2_t b) {
    return a.x * b.x + a.y * b.y;
}

float vec2_cross(vec2_t a, vec2_t b) {
    return a.x * b.y - a.y * b.x;
}

float vec2_length_sq(vec2_t v) {
    return v.x * v.x + v.y * v.y;
}

float vec2_length(vec2_t v) {
    return sqrtf(vec2_length_sq(v));
}

vec2_t vec2_normalize(vec2_t v) {
    float len = vec2_length(v);
    if (len > 1e-6f) {
        return vec2_create(v.x / len, v.y / len);
    }
    return vec2_create(0.0f, 0.0f);
}

float vec2_distance(vec2_t a, vec2_t b) {
    return vec2_length(vec2_sub(a, b));
}
