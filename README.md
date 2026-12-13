# C11 2D Rigid-Body Physics Engine

A modular, zero-dependency **2D Rigid-Body Physics Engine** written in C11. It features Semi-Implicit Euler integration, sub-stepped simulation loops, impulse-based collision resolution with Coulomb friction, and a double-buffered **60 FPS Win32 GDI interactive sandbox**.

## Key Features

- **Portable C11 Core:** Separates platform-independent physics math (`vec2`, `body`, `collision`, `world`) from the rendering layer so the core engine compiles cleanly on Windows, Linux, and macOS.
- **Multi-Shape Collision Detection:** Supports **Circle-Circle**, **Box-Box (AABB)**, and **Circle-Box** contact manifold generation (collision normal and penetration depth).
- **Impulse Resolution & Coulomb Friction:** Computes restitution-based velocity impulses and tangential friction impulses along contact manifolds while preserving linear momentum.
- **Positional Correction & Sub-Stepping:** Prevents object sinking under continuous gravity via penetration slop correction and divides frame time into sub-steps to reduce tunneling.
- **60 FPS Interactive Win32 Sandbox:** Real-time double-buffered visualization allowing users to spawn circles and boxes, toggle gravity, and trigger upward impulse blasts.

## Simulation Pipeline

```text
  world_step(dt, substeps)
         │
         ▼  (Repeats for each sub-step: sub_dt = dt / substeps)
  ┌─────────────────────────────────────────┐
  │ 1. Force & Velocity Integration         │  ──► Semi-Implicit Euler
  │    v += (g + F * inv_mass) * sub_dt     │
  │    x += v * sub_dt                      │
  └────────────────────┬────────────────────┘
                       ▼
  ┌─────────────────────────────────────────┐
  │ 2. Broad & Narrow Phase Collision Check │  ──► Circle, AABB, Circle-Box
  │    Generates contact manifold (n, pen)  │
  └────────────────────┬────────────────────┘
                       ▼
  ┌─────────────────────────────────────────┐
  │ 3. Impulse Solver & Position Correction │  ──► Restitution + Friction
  └─────────────────────────────────────────┘
```

## Project Structure

```text
c-2d-physics-engine/
├── include/
│   ├── vec2.h              # 2D vector arithmetic & geometry helpers
│   ├── body.h              # Rigid-body properties (mass, restitution, friction)
│   ├── collision.h         # Contact manifold & impulse solver API
│   └── world.h             # Physics world container & simulation loop
├── src/
│   ├── vec2.c              # Vector operations implementation
│   ├── body.c              # Static/dynamic body constructors & force helpers
│   ├── collision.c         # Narrow-phase detection & Coulomb friction solver
│   └── world.c             # Sub-stepped Semi-Implicit Euler integrator
├── tests/
│   └── test_physics.c      # Kinematics, momentum conservation & AABB tests
├── examples/
│   └── sandbox_win32.c     # 60 FPS interactive Win32 GDI demo
├── Makefile
├── LICENSE
└── README.md
```

## Build & Run

### Using Make (Windows MinGW-w64 / Linux / macOS)
```bash
# Build and run unit tests (Windows)
mingw32-make test

# Build and launch the 60 FPS interactive sandbox (Windows)
mingw32-make run

# Linux / macOS (core physics tests)
make test
```

### Direct GCC Compilation
```bash
# Run physics unit tests
gcc -Wall -Wextra -std=c11 -O2 -Iinclude src/vec2.c src/body.c src/collision.c src/world.c tests/test_physics.c -lm -o test_physics
./test_physics

# Build 60 FPS Win32 sandbox (Windows)
gcc -Wall -Wextra -std=c11 -O2 -Iinclude src/vec2.c src/body.c src/collision.c src/world.c examples/sandbox_win32.c -lgdi32 -lm -o sandbox.exe
./sandbox.exe
```

## Sandbox Controls

| Input | Action |
| :--- | :--- |
| **Left Click** | Spawn a dynamic circle at cursor position |
| **Right Click** | Spawn a dynamic box at cursor position |
| **Space** | Apply an upward impulse blast to all dynamic bodies |
| **G** | Toggle gravity on / off |
| **R** | Reset the arena to its initial state |
| **Esc** | Exit the simulation |
