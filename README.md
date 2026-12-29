# Umbra

![Umbra's eclipse reflected in polished spheres and a tiled floor](./eclipse.svg)

Umbra is a C++17 ray tracer that renders a neon eclipse using only the CPU. Every pixel starts as a camera ray. At a polished surface that ray can bounce to another sphere, the grid below or a ring of light. Try rendering the same scene twice with reflections on and off.

## Render a frame

Use a C++17 compiler with standard thread support. No graphics libraries or GPU are required.

```sh
g++ -std=c++17 -O3 -pthread main.cpp -o umbra
./umbra eclipse.bmp 960 2 4 4
./umbra matte.bmp 960 2 4 0
```

Open the BMP files side by side. Look for the eclipse on the small front spheres. The second image keeps direct lighting and shadows, but stops before tracing reflected rays. The renderer replaces the specified output file on each run.

| Argument | Default | Meaning |
| --- | --- | --- |
| Output | `eclipse.bmp` | 24-bit Windows bitmap |
| Width | 960 | 64–4096 pixels, with height rounded down to a 16:9 frame |
| Sample grid | 2 | 1–8 per axis. A grid of 2 casts four primary rays per pixel |
| Workers | 4 | 1–64 CPU threads, including the main thread |
| Bounces | 4 | 0–10 additional reflections |

## Inside the renderer

- **Visibility.** A nearest-hit query tests the floor and every sphere. Shadow rays stop at each point light. A small offset prevents a reflected ray from hitting its own starting point.
- **Shading.** The annulus is an analytic glow clipped against the nearest object. Reflections get stronger at grazing angles. A filmic curve maps bright values into the output range.
- **Scheduling.** Workers claim independent scanlines through an atomic counter. Each pixel accumulates its samples in a fixed order, so thread scheduling never changes the output on a given build.

The scene is deliberately small. Intersection work grows linearly with the number of spheres per ray. The renderer uses artistic lighting and hard shadows. It does not simulate indirect diffuse light. Change the spheres in `Scene` in `umbra.hpp` to compose another image.

## Verify

```sh
g++ -std=c++17 -O2 -pthread tests.cpp -o umbra-tests
./umbra-tests
```

The checks cover ray geometry, hidden lights, worker determinism, invalid parameters and bitmap layout. The cover is a compressed copy of the output from `./umbra eclipse.bmp 1600 4 8 4`.
