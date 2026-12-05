# ccompose

Small C wrapper around [Clay](https://github.com/nicbarker/clay) for building immediate-mode UI layouts, with a raylib renderer and Jetpack Compose like syntax.

https://github.com/user-attachments/assets/fe96f1e4-a488-43ab-9836-6cfcc1ade4ca

source: [muslimtify](https://github.com/muslimtify-org/muslimtify)

## Example

```c
#include "ccompose.h"

int main(void) {
    CC_SetWindow(480, 320, "hi");
    CC_Init();

    bool quit = false;
    while (CC_Running() && !quit) {
        CC_Begin();

        Column("Root",
               .layout = { .sizing = { Grow(), Grow() },
                           .padding = PadAll(24),
                           .childGap = 12,
                           .childAlignment = { .x = AlignXCenter(),
                                               .y = AlignYCenter() } },
               .backgroundColor = Color(18, 18, 20, 255)) {

            Text("Hello, ccompose!",
                 .textColor = Color(236, 236, 236, 255),
                 .fontSize  = 28);

            if (CC_Clicked("Quit")) quit = true;
            Button("Quit",
                   .layout = { .padding = PadAll(12) },
                   .backgroundColor = CC_Hovered("Quit")
                                          ? Color(80, 140, 220, 255)
                                          : Color(40, 100, 200, 255),
                   .cornerRadius = RadiusAll(6)) {
                Text("Quit",
                     .textColor = Color(255, 255, 255, 255),
                     .fontSize  = 16);
            }
        }

        CC_End();
    }

    CC_Shutdown();
    return 0;
}
```

## Build

Needs CMake 3.23+ and a C11 compiler. raylib 5.5 is downloaded automatically if it isn't installed.

```bash
cmake -S . -B build
cmake --build build
./build/examples/ccompose_demo
ctest --test-dir build --output-on-failure
```

| Backend | CMake flag | Renders to |
| --- | --- | --- |
| raylib | `-DCCOMPOSE_BACKEND_RAYLIB=ON` (default) | native window, or the browser via WASM |
| headless | `-DCCOMPOSE_BACKEND_RAYLIB=OFF` | nothing, for tests and CI |

## Prebuilt SDK

Each [release](https://github.com/rizukirr/ccompose/releases) attaches a ready-to-link SDK for Linux x86_64, Linux arm64, macOS (universal), Windows x64 (MSVC) and Windows x64 (MinGW). Each archive holds the headers, static `ccompose` and `raylib` libraries, and a CMake package, so no build step or raylib install is needed:

```cmake
find_package(ccompose REQUIRED)   # configure with -DCMAKE_PREFIX_PATH=/path/to/sdk
target_link_libraries(my_app PRIVATE ccompose::ccompose)
```

The `README.md` inside each archive lists the link flags for other build systems.

## Documentation

Everything else is in the official ccompose [website](https://rizukirr.github.io/ccompose-web)
