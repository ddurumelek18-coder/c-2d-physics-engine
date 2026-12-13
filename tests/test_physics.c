#include "world.h"
#include "collision.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static int approx_equal(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static void test_vector_math(void) {
    vec2_t a = vec2_create(3.0f, 4.0f);
    vec2_t b = vec2_create(1.0f, -2.0f);

    assert(approx_equal(vec2_length(a), 5.0f, 1e-5f));

    vec2_t sum = vec2_add(a, b);
    assert(approx_equal(sum.x, 4.0f, 1e-5f));
    assert(approx_equal(sum.y, 2.0f, 1e-5f));

    assert(approx_equal(vec2_dot(a, b), -5.0f, 1e-5f));
    assert(approx_equal(vec2_cross(a, b), -10.0f, 1e-5f));

    vec2_t norm = vec2_normalize(a);
    assert(approx_equal(vec2_length(norm), 1.0f, 1e-5f));

    printf("[PASS] Test 1: 2D vektor islemleri dogrulandi.\n");
}

static void test_gravity_free_fall(void) {
    world_t world;
    assert(world_init(&world, 8, vec2_create(0.0f, 100.0f)) == 0);

    body_t ball = body_create_circle(vec2_create(0.0f, 0.0f), 10.0f, 1.0f, 0.5f);
    int idx = world_add_body(&world, ball);
    assert(idx == 0);

    /* 1.0 saniye boyunca 60 FPS (dt = 1/60) adimlarla ilerlet */
    float dt = 1.0f / 60.0f;
    for (int i = 0; i < 60; i++) {
        world_step(&world, dt, 4);
    }

    /* v = g * t = 100 * 1 = 100 m/s, y ≈ 0.5 * g * t^2 = 50 m */
    assert(approx_equal(world.bodies[idx].velocity.y, 100.0f, 0.1f));
    assert(approx_equal(world.bodies[idx].position.y, 50.0f, 1.5f));

    world_destroy(&world);
    printf("[PASS] Test 2: Yercekimi altinda serbest dusus kinematigi dogrulandi.\n");
}

static void test_elastic_momentum_conservation(void) {
    world_t world;
    assert(world_init(&world, 8, vec2_create(0.0f, 0.0f)) == 0);

    body_t b1 = body_create_circle(vec2_create(0.0f, 0.0f), 15.0f, 2.0f, 1.0f);
    b1.velocity = vec2_create(50.0f, 0.0f);
    b1.friction = 0.0f;

    body_t b2 = body_create_circle(vec2_create(40.0f, 0.0f), 15.0f, 3.0f, 1.0f);
    b2.velocity = vec2_create(-20.0f, 0.0f);
    b2.friction = 0.0f;

    float initial_momentum = b1.mass * b1.velocity.x + b2.mass * b2.velocity.x;

    world_add_body(&world, b1);
    world_add_body(&world, b2);

    for (int i = 0; i < 60; i++) {
        world_step(&world, 1.0f / 60.0f, 4);
    }

    float final_momentum = world.bodies[0].mass * world.bodies[0].velocity.x +
                           world.bodies[1].mass * world.bodies[1].velocity.x;

    /* Carpisma sonrasi yonler tersine donmeli ve toplam momentum korunmali */
    assert(world.bodies[0].velocity.x < 0.0f);
    assert(world.bodies[1].velocity.x > 0.0f);
    assert(approx_equal(initial_momentum, final_momentum, 0.05f));

    world_destroy(&world);
    printf("[PASS] Test 3: Tam esnek carpisma ve momentum korunumu dogrulandi.\n");
}

static void test_floor_bounce_and_rest(void) {
    world_t world;
    assert(world_init(&world, 8, vec2_create(0.0f, 500.0f)) == 0);

    /* Statik zemin (y = 200, yukseklik = 20 -> ust yuzey y = 190) */
    body_t floor_box = body_create_box(vec2_create(100.0f, 200.0f), 400.0f, 20.0f, 0.0f, 0.6f);
    /* Dinamik top (yaricap = 10 -> denge merkezi y = 180) */
    body_t ball = body_create_circle(vec2_create(100.0f, 100.0f), 10.0f, 1.0f, 0.6f);

    world_add_body(&world, floor_box);
    int ball_idx = world_add_body(&world, ball);

    /* 3 saniye simule et: top sekmeli ve zeminin icine gomulmeden durmali */
    for (int i = 0; i < 180; i++) {
        world_step(&world, 1.0f / 60.0f, 6);
    }

    assert(approx_equal(world.bodies[ball_idx].position.y, 180.0f, 1.0f));
    assert(fabsf(world.bodies[ball_idx].velocity.y) < 5.0f);

    world_destroy(&world);
    printf("[PASS] Test 4: Zemin carpisma tepkisi ve denge konumu dogrulandi.\n");
}

static void test_aabb_box_collision(void) {
    body_t box_a = body_create_box(vec2_create(0.0f, 0.0f), 40.0f, 40.0f, 1.0f, 0.5f);
    body_t box_b = body_create_box(vec2_create(30.0f, 0.0f), 40.0f, 40.0f, 1.0f, 0.5f);

    manifold_t m;
    int hit = collision_check(&box_a, &box_b, &m);
    assert(hit == 1);
    assert(approx_equal(m.penetration, 10.0f, 1e-4f));
    assert(approx_equal(m.normal.x, 1.0f, 1e-4f));

    collision_positional_correction(&m);
    assert(box_b.position.x - box_a.position.x > 30.0f);

    printf("[PASS] Test 5: AABB kutu-kutu carpisma ve konum duzeltme dogrulandi.\n");
}

int main(void) {
    printf("=== 2D Katı Cisim Fizik Motoru Test Paketi Basliyor ===\n");
    test_vector_math();
    test_gravity_free_fall();
    test_elastic_momentum_conservation();
    test_floor_bounce_and_rest();
    test_aabb_box_collision();
    printf("=== Tum Fizik Testleri Basariyla Tamamlandi ===\n");
    return 0;
}
