#ifndef WORLD_H
#define WORLD_H

#include "body.h"
#include <stddef.h>

typedef struct {
    body_t *bodies;
    size_t  count;
    size_t  capacity;
    vec2_t  gravity;
} world_t;

int  world_init(world_t *world, size_t capacity, vec2_t gravity);
void world_destroy(world_t *world);
int  world_add_body(world_t *world, body_t body);
void world_clear_dynamic(world_t *world);
void world_step(world_t *world, float dt, int substeps);

#endif /* WORLD_H */
