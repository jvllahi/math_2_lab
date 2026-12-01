# Laboratory 3 · Mathematics II · 2026

Implement 3D affine transformations in [assignment/Matrix4x4.cpp](assignment/Matrix4x4.cpp).
The [assignment handout](docs/LabAssignment3.pdf) includes the mathematical background,
implementation contracts, report questions, testing instructions, and submission details.
The [LaTeX source](docs/LabAssignment3.tex) is included.

This starter adapts the [original Lab 3 assignment](https://github.com/oriolsors-citm/Lab-3-Transformacions-Afins)
to the geometry and algebra used in Labs 1 and 2.

## 1) Previous labs

Copy your completed work into Lab 3 before configuring any preset. Lab 3
builds without sibling lab folders once these files are in place.

```text
lab3/
  algebra/       # from your completed Lab 1 implementation
    LinAlgebra.cpp
    LinAlgebra.hpp
  rotations/     # from your completed Lab 2 implementation
    Matrix3x3.cpp
    Matrix3x3.hpp
    Quat.cpp
    Quat.hpp
```

CMake stops if any of these six files is missing. Git ignores `algebra/`
and `rotations/` so your earlier work stays local. The supplied `helpers/`
already contains Lab 2's `Geometry` and `Numerics` sources. They provide
`Vec3`, matrix allocation, and other support used by the completed files.

`Matrix4x4` contains a Lab 1 `Matrix`, and `Vec4` contains a Lab 1 `Vector`.
Use `At(row, col)` for matrix entries and `v[i]` for vector components.
A `Vec4` stores `x`, `y`, `z`, and `w` at indices 0 through 3. `Algebra()`
returns a read-only reference to the underlying generic type. Quaternions
use `(s, x, y, z)`, with the scalar first.

## 2) Assignment

Implement the TODOs in `assignment/Matrix4x4.cpp` using the Lab 1 algebra
and Lab 2 rotation helpers. The supplied [Homogeneous.cpp](helpers/Homogeneous.cpp)
implements storage, identity, indexing, and the 4D products. Use `left * right`
or `matrix * vector` to call the Lab 1 products through the Lab 3 types.

| Exercise | Operations |
| --- | --- |
| 1. Homogeneous coordinates and construction | `IsAffine`, `TransformPoint`, `TransformVector`, `Translate`, `Scale`, both `Rotate` and `FromTRS` overloads |
| 2. Inversion and reading components | `InverseTR`, `InverseTRS`, `GetTranslation`, `GetRotation`, `GetRotationQuat`, `GetScale`, `GetRotationScale` |
| 3. Editing components | `SetTranslation`, `SetScale`, `SetRotationScale`, both `SetRotation` and `SetTRS` overloads |

Matrices are stored in row-major order and act on column vectors. A TRS
transformation is `T * R * S`, so it scales first, rotates second, and
translates last.

## 3) Build and run

Install CMake 3.24 or later and a C++17 compiler. The app uses SDL3, OpenGL,
and Dear ImGui. On Linux, install the OpenGL development libraries and the
system dependencies needed to build SDL3. The first app build downloads SDL3
and Dear ImGui.

From `lab3/`, run:

```sh
cmake --preset default
cmake --build --preset default --parallel
```

Run `./build/bin/lab3` on Linux or macOS, or `.\build\bin\lab3.exe` in
Windows PowerShell. Rebuild and reopen the app after editing the assignment.
For a library-only build without GUI dependencies, use `headless` for both
commands.

For a separate solution build, put a completed `Matrix4x4.cpp` in
`lab3/solution/` and use the `solution` preset for both commands. It builds
`build-solution/bin/lab3` (with `.exe` on Windows). You can include a matching
`Matrix4x4.hpp` in that folder or use the assignment header. The
`solution-headless` preset builds only the library. Git ignores `solution/`.

### Tests

The [tests/](tests/) folder contains a GoogleTest suite for the affine
operations. Both test presets build without SDL3, OpenGL, or a display.
CMake uses a local GoogleTest installation or downloads it on first configuration.

Run the tests against the assignment implementation:

```sh
cmake --preset default-tests
cmake --build --preset default-tests --parallel
ctest --preset default-tests
```

Tests for unfinished TODOs are expected to fail, and the supplied geometry
tests should pass from the start. To run the same suite against the local
solution, use `solution-tests` for all three commands.

## 4) Check your work

Choose an **Operation** and click **Load example**, or enter your own values.
**Run operation** checks your result against the supplied reference. While a
TODO remains, its operation reports `Not yet implemented`. The app compares
numerical values within tolerance, accepts either sign of a unit quaternion,
and checks both multiplication orders for inverses.

The examples include identity, translation and rotation, non-uniform scale,
negative scale, zero scale, and a non-affine matrix. Euler inputs in the app
are in degrees and are converted to radians for Lab 2.
