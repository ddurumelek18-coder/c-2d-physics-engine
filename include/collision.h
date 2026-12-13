#ifndef COLLISION_H
#define COLLISION_H

#include "body.h"

typedef struct {
    body_t *a;
    body_t *b;
    vec2_t  normal;       /* A'dan B'ye dogru birim carpışma normali */
    float   penetration;  /* Ic ice gecme derinligi */
    int     colliding;    /* 1 ise carpisma var, 0 ise yok */
} manifold_t;

/* Iki cisim arasinda carpisma kontrolu yapar ve manifold verisini doldurur */
int  collision_check(body_t *a, body_t *b, manifold_t *m);

/* Carpisma aninda esneklik ve surtunmeye gore hiz itkisi (impulse) uygular */
void collision_resolve(manifold_t *m);

/* Cisimlerin yercekimi altinda birbirinin icine gomulmesini onler */
void collision_positional_correction(manifold_t *m);

#endif /* COLLISION_H */
