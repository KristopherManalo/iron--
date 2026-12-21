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

### Reporting
- List tests added or modified.
- Report build and test results.
