#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "world.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define WINDOW_WIDTH   960
#define WINDOW_HEIGHT  640
#define MAX_BODIES     256
#define DEFAULT_GRAVITY 680.0f

static world_t g_world;
static int     g_gravity_enabled = 1;

static const uint32_t PALETTE[] = {
    0x3498DB, /* Mavi */
    0xE74C3C, /* Kirmizi */
    0x2ECC71, /* Yesil */
    0xF1C40F, /* Sari */
    0x9B59B6, /* Mor */
    0x1ABC9C, /* Turkuaz */
    0xE67E22  /* Turuncu */
};

static COLORREF hex_to_colorref(uint32_t hex) {
    BYTE r = (BYTE)((hex >> 16) & 0xFF);
    BYTE g = (BYTE)((hex >> 8) & 0xFF);
    BYTE b = (BYTE)(hex & 0xFF);
    return RGB(r, g, b);
}

static uint32_t random_color(void) {
    size_t n = sizeof(PALETTE) / sizeof(PALETTE[0]);
    return PALETTE[(size_t)rand() % n];
}

static float random_range(float min_v, float max_v) {
    float t = (float)rand() / (float)RAND_MAX;
    return min_v + t * (max_v - min_v);
}

static void spawn_circle_at(float x, float y) {
    float radius = random_range(12.0f, 24.0f);
    float mass   = radius * 0.25f;
    float rest   = random_range(0.65f, 0.88f);

    body_t c = body_create_circle(vec2_create(x, y), radius, mass, rest);
    c.velocity = vec2_create(random_range(-120.0f, 120.0f), random_range(-40.0f, 40.0f));
    c.color = random_color();
    world_add_body(&g_world, c);
}

static void spawn_box_at(float x, float y) {
    float size = random_range(24.0f, 42.0f);
    float mass = size * 0.2f;
    float rest = random_range(0.35f, 0.60f);

    body_t b = body_create_box(vec2_create(x, y), size, size, mass, rest);
    b.velocity = vec2_create(random_range(-90.0f, 90.0f), 0.0f);
    b.color = random_color();
    world_add_body(&g_world, b);
}

static void setup_arena(void) {
    world_clear_dynamic(&g_world);

    /* Ilk acilista statik duvarlar yoksa olustur */
    if (g_world.count == 0) {
        uint32_t wall_color = 0x34495E;

        /* Zemin ve tavan */
        body_t floor_b = body_create_box(vec2_create(480.0f, 595.0f), 940.0f, 30.0f, 0.0f, 0.7f);
        body_t ceil_b  = body_create_box(vec2_create(480.0f, 15.0f),  940.0f, 30.0f, 0.0f, 0.7f);
        /* Sol ve sag duvarlar */
        body_t left_w  = body_create_box(vec2_create(15.0f, 305.0f),  30.0f, 560.0f, 0.0f, 0.7f);
        body_t right_w = body_create_box(vec2_create(945.0f, 305.0f), 30.0f, 560.0f, 0.0f, 0.7f);
        /* Orta platformlar */
        body_t plat_l  = body_create_box(vec2_create(270.0f, 380.0f), 240.0f, 18.0f, 0.0f, 0.8f);
        body_t plat_r  = body_create_box(vec2_create(690.0f, 290.0f), 240.0f, 18.0f, 0.0f, 0.8f);

        floor_b.color = wall_color;
        ceil_b.color  = wall_color;
        left_w.color  = wall_color;
        right_w.color = wall_color;
        plat_l.color  = 0x5D6D7E;
        plat_r.color  = 0x5D6D7E;

        world_add_body(&g_world, floor_b);
        world_add_body(&g_world, ceil_b);
        world_add_body(&g_world, left_w);
        world_add_body(&g_world, right_w);
        world_add_body(&g_world, plat_l);
        world_add_body(&g_world, plat_r);
    }

    /* Baslangic sahnesine ornek cisimler yerlestir */
    for (int i = 0; i < 6; i++) {
        spawn_circle_at(220.0f + (float)i * 95.0f, 110.0f + (float)(i % 2) * 35.0f);
    }
    for (int i = 0; i < 4; i++) {
        spawn_box_at(300.0f + (float)i * 110.0f, 200.0f);
    }
}

static void apply_upward_blast(void) {
    for (size_t i = 0; i < g_world.count; i++) {
        body_t *b = &g_world.bodies[i];
        if (!body_is_static(b)) {
            vec2_t impulse = vec2_create(random_range(-180.0f, 180.0f), -420.0f * b->mass);
            body_apply_impulse(b, impulse);
        }
    }
}

static void render_scene(HDC hdc, int width, int height) {
    /* Titresimsiz cizim icin arka plan tamponu (Backbuffer) */
    HDC     mem_dc  = CreateCompatibleDC(hdc);
    HBITMAP mem_bmp = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP old_bmp = (HBITMAP)SelectObject(mem_dc, mem_bmp);

    /* Koyu arka plan */
    RECT bg_rect = {0, 0, width, height};
    HBRUSH bg_brush = CreateSolidBrush(RGB(22, 27, 34));
    FillRect(mem_dc, &bg_rect, bg_brush);
    DeleteObject(bg_brush);

    HPEN border_pen = CreatePen(PS_SOLID, 1, RGB(240, 246, 252));
    HPEN old_pen    = (HPEN)SelectObject(mem_dc, border_pen);

    for (size_t i = 0; i < g_world.count; i++) {
        const body_t *b = &g_world.bodies[i];
        HBRUSH brush = CreateSolidBrush(hex_to_colorref(b->color));
        HBRUSH old_brush = (HBRUSH)SelectObject(mem_dc, brush);

        if (b->shape == SHAPE_CIRCLE) {
            int left   = (int)(b->position.x - b->radius);
            int top    = (int)(b->position.y - b->radius);
            int right  = (int)(b->position.x + b->radius);
            int bottom = (int)(b->position.y + b->radius);
            Ellipse(mem_dc, left, top, right, bottom);
        } else {
            int left   = (int)(b->position.x - b->width * 0.5f);
            int top    = (int)(b->position.y - b->height * 0.5f);
            int right  = (int)(b->position.x + b->width * 0.5f);
            int bottom = (int)(b->position.y + b->height * 0.5f);
            Rectangle(mem_dc, left, top, right, bottom);
        }

        SelectObject(mem_dc, old_brush);
        DeleteObject(brush);
    }

    SelectObject(mem_dc, old_pen);
    DeleteObject(border_pen);

    /* Ust bilgi cubugu (HUD) */
    SetBkMode(mem_dc, TRANSPARENT);
    SetTextColor(mem_dc, RGB(230, 237, 243));

    char hud[180];
    snprintf(
        hud,
        sizeof(hud),
        "C11 2D Physics Engine | Cisimler: %zu/%d | Yercekimi: %s | [Sol Tik]: Top  [Sag Tik]: Kutu  [Space]: Ziplama  [G]: Yercekimi  [R]: Sifirla",
        g_world.count,
        MAX_BODIES,
        g_gravity_enabled ? "ACIK" : "KAPALI"
    );
    TextOutA(mem_dc, 40, 38, hud, (int)strlen(hud));

    /* Tamponu ekrana kopyala */
    BitBlt(hdc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);

    SelectObject(mem_dc, old_bmp);
    DeleteObject(mem_bmp);
    DeleteDC(mem_dc);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_LBUTTONDOWN: {
            float x = (float)(short)LOWORD(lparam);
            float y = (float)(short)HIWORD(lparam);
            spawn_circle_at(x, y);
            return 0;
        }
        case WM_RBUTTONDOWN: {
            float x = (float)(short)LOWORD(lparam);
            float y = (float)(short)HIWORD(lparam);
            spawn_box_at(x, y);
            return 0;
        }
        case WM_KEYDOWN: {
            if (wparam == VK_SPACE) {
                apply_upward_blast();
            } else if (wparam == 'R') {
                setup_arena();
            } else if (wparam == 'G') {
                g_gravity_enabled = !g_gravity_enabled;
                g_world.gravity = g_gravity_enabled
                    ? vec2_create(0.0f, DEFAULT_GRAVITY)
                    : vec2_create(0.0f, 0.0f);
            } else if (wparam == VK_ESCAPE) {
                PostQuitMessage(0);
            }
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wparam, lparam);
    }
}

int main(void) {
    srand((unsigned int)time(NULL));

    if (world_init(&g_world, MAX_BODIES, vec2_create(0.0f, DEFAULT_GRAVITY)) != 0) {
        fprintf(stderr, "Fizik dunyasi baslatilamadi.\n");
        return 1;
    }
    setup_arena();

    HINSTANCE hinst = GetModuleHandleA(NULL);
    WNDCLASSA wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc   = window_proc;
    wc.hInstance     = hinst;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.lpszClassName = "C2DPhysicsSandboxClass";

    if (!RegisterClassA(&wc)) {
        world_destroy(&g_world);
        return 1;
    }

    HWND hwnd = CreateWindowExA(
        0,
        wc.lpszClassName,
        "C11 2D Rigid-Body Physics Engine - Interactive Sandbox",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        NULL, NULL, hinst, NULL
    );

    if (!hwnd) {
        world_destroy(&g_world);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    printf("Pencere acildi! Sol tik: Top ekle | Sag tik: Kutu ekle | Space: Ziplama | G: Yercekimi | R: Sifirla\n");

    MSG msg;
    memset(&msg, 0, sizeof(msg));
    int running = 1;
    DWORD last_tick = GetTickCount();

    while (running) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = 0;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        DWORD now = GetTickCount();
        float dt  = (float)(now - last_tick) / 1000.0f;
        last_tick = now;

        /* Pencere suruklenirken buyuk zaman sicramalarini sinirla */
        if (dt > 0.05f) {
            dt = 0.05f;
        }
        if (dt > 0.0f) {
            world_step(&g_world, dt, 6);
        }

        HDC hdc = GetDC(hwnd);
        render_scene(hdc, WINDOW_WIDTH, WINDOW_HEIGHT);
        ReleaseDC(hwnd, hdc);

        Sleep(16); /* ~60 FPS */
    }

    world_destroy(&g_world);
    return 0;
}
