#ifndef VEC2_H
#define VEC2_H

typedef struct {
    float x;
    float y;
} vec2_t;

vec2_t vec2_create(float x, float y);
vec2_t vec2_add(vec2_t a, vec2_t b);
vec2_t vec2_sub(vec2_t a, vec2_t b);
vec2_t vec2_scale(vec2_t v, float s);
float  vec2_dot(vec2_t a, vec2_t b);
float  vec2_cross(vec2_t a, vec2_t b);
float  vec2_length_sq(vec2_t v);
float  vec2_length(vec2_t v);
vec2_t vec2_normalize(vec2_t v);
float  vec2_distance(vec2_t a, vec2_t b);

#endif /* VEC2_H */
