#include "collision.h"
#include <math.h>

static float clamp_f(float val, float min_v, float max_v) {
    if (val < min_v) return min_v;
    if (val > max_v) return max_v;
    return val;
}

static int check_circle_circle(body_t *a, body_t *b, manifold_t *m) {
    vec2_t delta = vec2_sub(b->position, a->position);
    float  r_sum = a->radius + b->radius;
    float  dist_sq = vec2_length_sq(delta);

    if (dist_sq >= r_sum * r_sum) {
        m->colliding = 0;
        return 0;
    }

    float dist = sqrtf(dist_sq);
    m->colliding = 1;

    if (dist > 1e-6f) {
        m->penetration = r_sum - dist;
        m->normal = vec2_scale(delta, 1.0f / dist);
    } else {
        /* Iki kure tam olarak ayni merkezdeyse sabit bir ayirma yonu sec */
        m->penetration = a->radius;
        m->normal = vec2_create(0.0f, 1.0f);
    }
    return 1;
}

static int check_box_box(body_t *a, body_t *b, manifold_t *m) {
    vec2_t delta = vec2_sub(b->position, a->position);

    float a_half_w = a->width * 0.5f;
    float b_half_w = b->width * 0.5f;
    float x_overlap = a_half_w + b_half_w - fabsf(delta.x);

    if (x_overlap <= 0.0f) {
        m->colliding = 0;
        return 0;
    }

    float a_half_h = a->height * 0.5f;
    float b_half_h = b->height * 0.5f;
    float y_overlap = a_half_h + b_half_h - fabsf(delta.y);

    if (y_overlap <= 0.0f) {
        m->colliding = 0;
        return 0;
    }

    m->colliding = 1;

    /* En az ic ice gecme yasanan ekseni carpisma normali olarak sec */
    if (x_overlap < y_overlap) {
        m->penetration = x_overlap;
        m->normal = (delta.x < 0.0f) ? vec2_create(-1.0f, 0.0f) : vec2_create(1.0f, 0.0f);
    } else {
        m->penetration = y_overlap;
        m->normal = (delta.y < 0.0f) ? vec2_create(0.0f, -1.0f) : vec2_create(0.0f, 1.0f);
    }
    return 1;
}

static int check_box_circle(body_t *box, body_t *circle, manifold_t *m) {
    vec2_t delta = vec2_sub(circle->position, box->position);
    float  half_w = box->width * 0.5f;
    float  half_h = box->height * 0.5f;

    /* Kure merkezini kutunun sinirlari icine izdusur */
    vec2_t closest = vec2_create(
        clamp_f(delta.x, -half_w, half_w),
        clamp_f(delta.y, -half_h, half_h)
    );

    int inside = 0;
    if (delta.x == closest.x && delta.y == closest.y) {
        inside = 1;
        /* Kure merkezi kutunun icindeyse en yakin kenara cek */
        if (fabsf(delta.x) > fabsf(delta.y)) {
            closest.x = (closest.x > 0.0f) ? half_w : -half_w;
        } else {
            closest.y = (closest.y > 0.0f) ? half_h : -half_h;
        }
    }

    vec2_t normal = vec2_sub(delta, closest);
    float  dist_sq = vec2_length_sq(normal);
    float  r = circle->radius;

    if (dist_sq > r * r && !inside) {
        m->colliding = 0;
        return 0;
    }

    float dist = sqrtf(dist_sq);
    m->colliding = 1;

    if (inside) {
        m->normal = (dist > 1e-6f) ? vec2_scale(normal, -1.0f / dist) : vec2_create(0.0f, -1.0f);
        m->penetration = r + dist;
    } else {
        m->normal = (dist > 1e-6f) ? vec2_scale(normal, 1.0f / dist) : vec2_create(0.0f, 1.0f);
        m->penetration = r - dist;
    }
    return 1;
}

int collision_check(body_t *a, body_t *b, manifold_t *m) {
    if (!a || !b || !m) {
        return 0;
    }

    m->a = a;
    m->b = b;
    m->colliding = 0;

    /* Iki cisim de statikse carpisma hesaplamaya gerek yok */
    if (body_is_static(a) && body_is_static(b)) {
        return 0;
    }

    if (a->shape == SHAPE_CIRCLE && b->shape == SHAPE_CIRCLE) {
        return check_circle_circle(a, b, m);
    }
    if (a->shape == SHAPE_BOX && b->shape == SHAPE_BOX) {
        return check_box_box(a, b, m);
    }
    if (a->shape == SHAPE_BOX && b->shape == SHAPE_CIRCLE) {
        return check_box_circle(a, b, m);
    }
    if (a->shape == SHAPE_CIRCLE && b->shape == SHAPE_BOX) {
        /* A ve B sirasini koruyarak normal yonunu ters cevir */
        int hit = check_box_circle(b, a, m);
        if (hit) {
            m->normal = vec2_scale(m->normal, -1.0f);
        }
        return hit;
    }

    return 0;
}

void collision_resolve(manifold_t *m) {
    if (!m || !m->colliding) {
        return;
    }

    body_t *a = m->a;
    body_t *b = m->b;
    float   inv_mass_sum = a->inv_mass + b->inv_mass;

    if (inv_mass_sum <= 0.0f) {
        return;
    }

    vec2_t rv = vec2_sub(b->velocity, a->velocity);
    float  vel_along_normal = vec2_dot(rv, m->normal);

    /* Cisimler zaten birbirinden uzaklasiyorsa itki uygulama */
    if (vel_along_normal > 0.0f) {
        return;
    }

    float e = fminf(a->restitution, b->restitution);
    float j = -(1.0f + e) * vel_along_normal;
    j /= inv_mass_sum;

    vec2_t impulse = vec2_scale(m->normal, j);
    a->velocity = vec2_sub(a->velocity, vec2_scale(impulse, a->inv_mass));
    b->velocity = vec2_add(b->velocity, vec2_scale(impulse, b->inv_mass));

    /* Tegetsel surtunme kuvveti (Coulomb friction) */
    rv = vec2_sub(b->velocity, a->velocity);
    vec2_t tangent = vec2_sub(rv, vec2_scale(m->normal, vec2_dot(rv, m->normal)));
    float  tangent_len = vec2_length(tangent);

    if (tangent_len > 1e-6f) {
        tangent = vec2_scale(tangent, 1.0f / tangent_len);
        float jt = -vec2_dot(rv, tangent) / inv_mass_sum;
        float mu = sqrtf(a->friction * b->friction);

        vec2_t friction_impulse;
        if (fabsf(jt) < j * mu) {
            friction_impulse = vec2_scale(tangent, jt);
        } else {
            friction_impulse = vec2_scale(tangent, -j * mu);
        }

        a->velocity = vec2_sub(a->velocity, vec2_scale(friction_impulse, a->inv_mass));
        b->velocity = vec2_add(b->velocity, vec2_scale(friction_impulse, b->inv_mass));
    }
}

void collision_positional_correction(manifold_t *m) {
    if (!m || !m->colliding) {
        return;
    }

    body_t *a = m->a;
    body_t *b = m->b;
    float   inv_mass_sum = a->inv_mass + b->inv_mass;

    if (inv_mass_sum <= 0.0f) {
        return;
    }

    const float percent = 0.4f;  /* Duzeltme orani */
    const float slop    = 0.01f; /* Titresimi onleyen tolerans payi */
    float correction_mag = fmaxf(m->penetration - slop, 0.0f) / inv_mass_sum * percent;
    vec2_t correction = vec2_scale(m->normal, correction_mag);

    a->position = vec2_sub(a->position, vec2_scale(correction, a->inv_mass));
    b->position = vec2_add(b->position, vec2_scale(correction, b->inv_mass));
}
