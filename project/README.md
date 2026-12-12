# Math II Project: Orbiting Object

![Viewing pipeline: local coordinates → M → world → V → view → P → clip → divide by w → NDC → viewport → 2D window](assets/orbiting-cube-logo.png)

Animate a 3D wireframe cube that spins as its center travels around a circle.
The starter provides the cube, the OpenGL viewer, and the controls. Your job
is to implement the motion and camera math using your code from Labs 1–3.

## What to do

1. In [Motion.cpp](assignment/Motion.cpp), implement `OrbitMotion::centerAt`
   for the circular path, `OrbitMotion::orientationAt` for the spin, and
   `movingObject` for the model transform.
2. In [Pipeline.cpp](assignment/Pipeline.cpp), implement the view transform,
   frustum, projection, and vertex processing through NDC.
3. Build and run the viewer. Open **Orbit settings** to vary the radius,
   periods, and spin axis. Pause to inspect a vertex, then try changing the
   field of view or resizing the window. Run the tests below.

Start with the circular orbit and fixed-axis spin so you can run the
supplied tests. Then you can explore either part of the motion independently.
`centerAt` can trace any path in world space, including a stationary center.
`orientationAt` can describe any rotation over time, including a steady
orientation or a rocking motion. To try your own combination, derive a
class from `Motion` and implement both methods. `movingObject` assembles
the same model transform from their results for every motion.

Keep your implementation in `assignment/`. You can reuse the functions in
[Helpers.hpp](helpers/Helpers.hpp) for cycle angles, near and far distance
validation, and checking whether a `Vec4` is finite. The
[project PDF](docs/Project.pdf) contains the theory, a worked example,
and the submission instructions.

## Use your lab code

Before running CMake, copy the files listed below from your completed
**Labs 1–3** into `project/lab/`.

| Lab | Required files |
| --- | --- |
| 1 | `LinAlgebra.cpp`, `LinAlgebra.hpp` |
| 2 | `Quat.cpp`, `Quat.hpp`, `Matrix3x3.cpp`, `Matrix3x3.hpp` |
| 3 | `Matrix4x4.cpp`, `Matrix4x4.hpp` |

Git ignores the lab files you copy into `project/lab/`. CMake compiles
those files alongside the project code in `assignment/`. The project
includes the required geometry and matrix support in `project/helpers/`.

<!-- If your completed files are elsewhere, pass
`-DPROJECT_LAB1_DIR=...`, `-DPROJECT_LAB2_DIR=...`, or
`-DPROJECT_LAB3_DIR=...` when configuring. Use the same overrides for both
the viewer and test presets. If you configured the project before the
`lab/` layout change, use `-U 'PROJECT_LAB?_DIR'` on the configure command
to clear the cached paths and pick up the new default. -->

## Build and run

You need CMake 3.24 or newer, a C++17 compiler, and an OpenGL 3.3 core
context. The first viewer configuration downloads SDL3 and Dear ImGui.

- **Windows:** Install Visual Studio with the *Desktop development with C++*
  workload.
- **Linux or Ubuntu on WSL:** Install a C++ compiler, OpenGL development
  headers, and SDL3 desktop backend dependencies (X11 or Wayland). On
  Ubuntu, an X11 setup can use `build-essential libgl1-mesa-dev libx11-dev
  libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev`. On WSL,
  use a display server such as WSLg.

From `project/`, configure and build on either platform:

```sh
cmake --preset default
cmake --build --preset default --parallel
```

Run `./build/bin/orbiting_cube` on Linux or WSL, or
`.\build\bin\orbiting_cube.exe` in Windows PowerShell. If CMake generates
a Visual Studio solution, you can also open it in `build/`, select
**Release**, and run the `orbiting_cube` target.

## Run the tests

From `project/` on either platform:

```sh
cmake --preset default-tests
cmake --build --preset default-tests --parallel
ctest --preset default-tests
```

The tests run without a display. The cube topology test should pass from
the start. The math tests will fail until you complete the TODOs.
