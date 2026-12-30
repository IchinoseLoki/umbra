# Umbra

**[Run online →](https://ichinoseloki.github.io/umbra/)** &nbsp; · &nbsp; **[Download ZIP ↓](https://github.com/IchinoseLoki/umbra/archive/refs/heads/main.zip)**

[![A neon eclipse reflected in polished spheres above a tiled floor](./eclipse.svg)](https://ichinoseloki.github.io/umbra/)

Umbra draws this scene with C++ and your CPU. You can see what the ray tracer does by making two images, one with reflections and one without. Look at the small spheres along the bottom when you compare them.

## Render in your browser

[Open Umbra](https://ichinoseloki.github.io/umbra/). The first render starts automatically. Set **Bounces** to **0** and click **Render** to see the reflections disappear. Try **4** to bring them back. Use **Save PNG** to keep the result.

The browser renderer uses JavaScript workers and the same scene and lighting calculations as the C++ version. For a faster preview, choose a smaller width or sample grid. The ZIP contains both versions.

## Make a bitmap with C++

[Download Umbra](https://github.com/IchinoseLoki/umbra/archive/refs/heads/main.zip), unzip it and find the folder containing `main.cpp` and `umbra.hpp`. Keep those files together. You need a C++17 compiler. The renderer doesn’t need a graphics card.

Choose your system below. The first command builds the renderer. Once it finishes, the second command draws the scene.

<details>
<summary><strong>Windows · Visual Studio Build Tools</strong></summary>

1. If you don't have a compiler, install [Microsoft's C++ build tools](https://learn.microsoft.com/en-us/cpp/build/walkthrough-compiling-a-native-cpp-program-on-the-command-line) with **Desktop development with C++**.
2. Open **Developer Command Prompt for Visual Studio** from the Start menu. This prompt knows where to find the compiler.
3. In File Explorer, open the folder containing `main.cpp` and copy its address. In the prompt, type `cd /d` and a space followed by the address in double quotes. Press Enter.
4. Run these lines one at a time.

```bat
cl /std:c++17 /EHsc /O2 /utf-8 main.cpp /Fe:umbra.exe
umbra.exe
```

If Windows doesn't recognize `cl`, check that you're using the Developer Command Prompt and that the C++ tools are installed.

</details>

<details>
<summary><strong>macOS or Linux · Terminal</strong></summary>

Open Terminal. Type `cd` followed by a space, drag the extracted folder into the window and press Enter. Run `g++ --version` to check for a compiler. On macOS, `xcode-select --install` installs the command line tools. On Ubuntu or Debian, install the `g++` package.

```sh
g++ -std=c++17 -O3 -pthread main.cpp -o umbra
./umbra
```

If the compiler can't find `main.cpp`, run `ls` to check that you're in the right folder.

</details>

**Open `eclipse.bmp` in the same folder.** Umbra saves a 960 × 540 image on disk. It doesn't open a preview window. Rendering again with the same filename replaces that image.

## Turn off the reflections

Keep `eclipse.bmp` open. Run the command for your system to draw a second image named `matte.bmp`.

**Windows**

```bat
umbra.exe matte.bmp 960 2 4 0
```

**macOS or Linux**

```sh
./umbra matte.bmp 960 2 4 0
```

The last number is the number of times a ray can bounce. With zero bounces, the glowing ring still appears in the sky, but its reflection disappears from the floor and spheres.

<details>
<summary><strong>Adjust the size, quality and speed</strong></summary>

The settings come after the program name, in this order.

| Setting | Default | What to try |
| --- | --- | --- |
| File | `eclipse.bmp` | Use a new name to keep the previous image. |
| Width | `960` | Try `1600` for a larger image. Width can be 64–4096 pixels. |
| Sample grid | `2` | A grid of 2 takes 4 samples per pixel. Try 4 for smoother edges. Range 1–8. |
| Workers | `4` | Choose 1–64 CPU threads. The same build gives identical pixels at every worker count. |
| Bounces | `4` | Choose 0–10. More bounces let you see reflections inside reflections. |

To match the cover, pass `cover.bmp 1600 4 8 4` after the program name. Open [umbra.hpp](./umbra.hpp) and look for `Scene` to change the spheres. Rebuild after editing the code.

</details>

<details>
<summary><strong>How the renderer works and how to test it</strong></summary>

For each ray, Umbra finds the closest sphere or floor intersection. Shadow rays check which lights are visible. Reflected rays start just above the surface so they don't hit it again immediately. The glow is an artistic effect. The renderer uses hard shadows and doesn't simulate diffuse light bouncing around the room.

Workers take turns claiming rows of pixels. Each pixel uses the same sample order regardless of which thread draws it. The tests check that different worker counts produce identical files on the same build.

**Windows Developer Command Prompt**

```bat
cl /std:c++17 /EHsc /O2 /utf-8 tests.cpp /Fe:umbra-tests.exe
umbra-tests.exe
```

**macOS or Linux**

```sh
g++ -std=c++17 -O2 -pthread tests.cpp -o umbra-tests
./umbra-tests
```

Look for `17 checks passed`.

</details>
