#include "world.h"
#include "collision.h"
#include <stdlib.h>

int world_init(world_t *world, size_t capacity, vec2_t gravity) {
    if (!world || capacity == 0) {
        return -1;
    }

    world->bodies = (body_t *)malloc(capacity * sizeof(body_t));
    if (!world->bodies) {
        return -1;
    }

    world->count    = 0;
    world->capacity = capacity;
    world->gravity  = gravity;
    return 0;
}

void world_destroy(world_t *world) {
    if (!world) {
        return;
    }
    free(world->bodies);
    world->bodies   = NULL;
    world->count    = 0;
    world->capacity = 0;
}

int world_add_body(world_t *world, body_t body) {
    if (!world || world->count >= world->capacity) {
        return -1;
    }
    int idx = (int)world->count;
    world->bodies[world->count++] = body;
    return idx;
}

void world_clear_dynamic(world_t *world) {
    if (!world) {
        return;
    }
    size_t write_idx = 0;
    for (size_t i = 0; i < world->count; i++) {
        if (body_is_static(&world->bodies[i])) {
            world->bodies[write_idx++] = world->bodies[i];
        }
    }
    world->count = write_idx;
}

void world_step(world_t *world, float dt, int substeps) {
    if (!world || dt <= 0.0f) {
        return;
    }
    if (substeps < 1) {
        substeps = 1;
    }

    float sub_dt = dt / (float)substeps;

    for (int step = 0; step < substeps; step++) {
        /* 1. Kuvvet ve hiz integrasyonu (Semi-Implicit Euler) */
        for (size_t i = 0; i < world->count; i++) {
            body_t *b = &world->bodies[i];
            if (body_is_static(b)) {
                continue;
            }

            vec2_t accel = vec2_add(world->gravity, vec2_scale(b->force, b->inv_mass));
            b->velocity = vec2_add(b->velocity, vec2_scale(accel, sub_dt));
            b->position = vec2_add(b->position, vec2_scale(b->velocity, sub_dt));
            b->force    = vec2_create(0.0f, 0.0f);
        }

        /* 2. Tum cisim ciftleri icin carpisma algilama ve cozumleme */
        for (size_t i = 0; i < world->count; i++) {
            for (size_t j = i + 1; j < world->count; j++) {
                manifold_t m;
                if (collision_check(&world->bodies[i], &world->bodies[j], &m)) {
                    collision_resolve(&m);
                    collision_positional_correction(&m);
                }
            }
        }
    }
}
