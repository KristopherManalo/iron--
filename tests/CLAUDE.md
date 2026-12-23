## Testing Instructions

### Project Context
C++23 Vulkan renderer using:
- CMake
- GoogleTest/CTest
- Vulkan
- GLFW
- GLM
- Slang

### Testing Guidelines
- Never modify the source files.
- Mirror the soure directory structure under `test/`.
- Append `Tests to the source filename.
- Avoid unnecesary dependencies.
- Ask for clarification if expected behavior is ambigious
  or cannot be derived.
- Use GoogleTest and follow existing test conventions.
- Use `test/types/SpriteSheetTests.cpp` as a reference for test structure.

### Running the tests
- The one-command entry point is `make test` (repo root). It runs the
  `linux-debug` preset configure, build, and `ctest` in order. On Windows the
  `DEBUG_PRESET` preset is `win-x64-debug`; the `linux-debug` preset is the
  correct one on Linux/WSL2.
  ```make
  make test
  ```
- Always run from the project root. `cmake --preset` reads
  `CMakePresets.json` from the CWD, so it fails if invoked from the build dir.
- Use CTest (not the raw binaries) to run tests: it sets each test's
  `WORKING_DIRECTORY` to the build dir, which is where the compiled
  `shaders/*.spv` live. Running `tests/TypesTests` / `tests/RendererTests`
  directly from the repo root fails with `Failed to open shaders/...spv`.
- Vulkan validation-layer text in the output (e.g. `dzn`, `libvulkan_gfxstream`,
  `VK_ERROR_INCOMPATIBLE_DRIVER`) is driver noise on WSL2, not a failure.
  Ignore it; the pass/fail summary is what matters.

### Reporting
- List tests added or modified.
- Report build and test results.
