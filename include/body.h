#ifndef BODY_H
#define BODY_H

#include "vec2.h"
#include <stdint.h>

typedef enum {
    SHAPE_CIRCLE = 0,
    SHAPE_BOX    = 1
} shape_type_t;

typedef struct {
    shape_type_t shape;
    vec2_t       position;
    vec2_t       velocity;
    vec2_t       force;

    float        mass;
    float        inv_mass;     /* Statik cisimler icin 0.0f */
    float        restitution;  /* Esneklik katsayisi: 0.0 (esnek degil) - 1.0 (tam esnek) */
    float        friction;     /* Surtunme katsayisi: 0.0 - 1.0 */

    /* Sekil boyutlari */
    float        radius;       /* SHAPE_CIRCLE icin yaricap */
    float        width;        /* SHAPE_BOX icin genislik */
    float        height;       /* SHAPE_BOX icin yukseklik */

    uint32_t     color;        /* Gorsel sahne icin RGB renk kodu */
} body_t;

body_t body_create_circle(vec2_t pos, float radius, float mass, float restitution);
body_t body_create_box(vec2_t pos, float width, float height, float mass, float restitution);
int    body_is_static(const body_t *body);
void   body_apply_force(body_t *body, vec2_t force);
void   body_apply_impulse(body_t *body, vec2_t impulse);

#endif /* BODY_H */
