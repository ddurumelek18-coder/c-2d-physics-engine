#include "body.h"

static float clamp_float(float val, float min_v, float max_v) {
    if (val < min_v) return min_v;
    if (val > max_v) return max_v;
    return val;
}

body_t body_create_circle(vec2_t pos, float radius, float mass, float restitution) {
    body_t b;
    b.shape       = SHAPE_CIRCLE;
    b.position    = pos;
    b.velocity    = vec2_create(0.0f, 0.0f);
    b.force       = vec2_create(0.0f, 0.0f);
    b.mass        = (mass > 0.0f) ? mass : 0.0f;
    b.inv_mass    = (mass > 0.0f) ? (1.0f / mass) : 0.0f;
    b.restitution = clamp_float(restitution, 0.0f, 1.0f);
    b.friction    = 0.2f;
    b.radius      = (radius > 0.0f) ? radius : 1.0f;
    b.width       = 0.0f;
    b.height      = 0.0f;
    b.color       = 0x3498DB;
    return b;
}

body_t body_create_box(vec2_t pos, float width, float height, float mass, float restitution) {
    body_t b;
    b.shape       = SHAPE_BOX;
    b.position    = pos;
    b.velocity    = vec2_create(0.0f, 0.0f);
    b.force       = vec2_create(0.0f, 0.0f);
    b.mass        = (mass > 0.0f) ? mass : 0.0f;
    b.inv_mass    = (mass > 0.0f) ? (1.0f / mass) : 0.0f;
    b.restitution = clamp_float(restitution, 0.0f, 1.0f);
    b.friction    = 0.3f;
    b.radius      = 0.0f;
    b.width       = (width > 0.0f) ? width : 1.0f;
    b.height      = (height > 0.0f) ? height : 1.0f;
    b.color       = 0xE67E22;
    return b;
}

int body_is_static(const body_t *body) {
    return (!body || body->inv_mass == 0.0f) ? 1 : 0;
}

void body_apply_force(body_t *body, vec2_t force) {
    if (!body || body_is_static(body)) {
        return;
    }
    body->force = vec2_add(body->force, force);
}

void body_apply_impulse(body_t *body, vec2_t impulse) {
    if (!body || body_is_static(body)) {
        return;
    }
    body->velocity = vec2_add(body->velocity, vec2_scale(impulse, body->inv_mass));
}
