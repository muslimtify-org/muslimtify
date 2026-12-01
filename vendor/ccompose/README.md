# ccompose

Small C wrapper around [Clay](https://github.com/nicbarker/clay) for building immediate-mode UI layouts, with a raylib renderer and Jetpack Compose like syntax.

## Demo Video

### Desktop
https://github.com/user-attachments/assets/ac652a43-b878-482c-8c30-154c5753e172

### Web Asm
https://github.com/user-attachments/assets/38088b72-dd5f-4c1e-8d39-860e27716d5a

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

## Documentation

Everything else is in the [wiki](https://github.com/rizukirr/ccompose/wiki):

- [Getting Started](https://github.com/rizukirr/ccompose/wiki/Getting-Started): first program and linking ccompose into your project
- [Building](https://github.com/rizukirr/ccompose/wiki/Building): Linux, macOS, Windows, MinGW cross-compiling, headless, CMake options
- [Web (WASM)](https://github.com/rizukirr/ccompose/wiki/Web): Emscripten build and the `CC_RUN_LOOP` portable main loop
- [API Reference](https://github.com/rizukirr/ccompose/wiki/API-Reference): every public macro, function and type
- [Troubleshooting](https://github.com/rizukirr/ccompose/wiki/Troubleshooting): common build and runtime errors

## Support

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/rizukirr)
