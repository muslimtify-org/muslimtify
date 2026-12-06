/* ccompose/core.h: Lifecycle: window setup, init, frame begin/end, shutdown,
 * main loop. Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_CORE_H
#define CCOMPOSE_CORE_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Lifecycle
 * =========================================================================
 *
 * ccompose bundles a raylib-based window, a Clay arena, and a default
 * text measure function behind six lifecycle calls. The typical program
 * shape is:
 *
 *     CC_SetWindow(w, h, title);   // optional, before CC_Init
 *     CC_Init();                   // once at startup
 *     while (CC_Running()) {       // main loop
 *         CC_Begin();              //   start a frame
 *         // ... Column/Row/Text macros here ...
 *         CC_End();                //   end frame, draw, present
 *     }
 *     CC_Shutdown();               // also runs via atexit()
 *
 * ccompose idles: after a frame it waits for input before drawing the
 * next one, unless something asked for frames (see CC_RequestFrames).
 *
 * You don't have to call CC_Shutdown() — it's registered with atexit()
 * inside CC_Init() — but doing so makes teardown order explicit if you
 * care.
 *
 * ------- Overriding the raylib backend's defaults ------------------------
 *
 * Override BEFORE CC_Init() (they're captured at init time):
 *
 *     CC_SetWindow(1280, 720, "My App");
 *     CC_SetWindowFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
 *     CC_SetBackground(Color(0, 0, 0, 255));
 *     CC_SetErrorHandler(my_error_sink);
 *
 * Override AFTER CC_Init() by calling Clay directly — once the Clay
 * context exists, its setters just mutate its state:
 *
 *     Clay_SetMeasureTextFunction(my_measure, my_user_data);
 *     Clay_SetLayoutDimensions((CC_Dimensions){w, h});
 *     Clay_SetPointerState((CC_Vector2){mx, my}, down);
 *     Clay_SetMaxElementCount(16384);   // note: affects next reset only
 *
 * For custom fonts, use CC_LoadFont() which returns a fontId you pass
 * to Text(.fontId = ..., .fontSize = ...), or to CC_InitFont() to make
 * it the default for every Text().
 *
 * If you outgrow this lifecycle and want full control (custom arena,
 * multiple Clay contexts, a non-raylib renderer), ignore CC_Init /
 * CC_Begin / CC_End entirely and call Clay_Initialize / Clay_BeginLayout
 * / Clay_EndLayout yourself. Every element macro in this header works
 * identically regardless of how Clay was set up.
 */

/* Set the window size and title used by the next CC_Init() call. Has no
 * effect after CC_Init() (changing the window mid-session is raylib's
 * job — call SetWindowSize / SetWindowTitle directly). Title pointer
 * must outlive the call; passing NULL leaves the previous title. */
void CC_SetWindow(int width, int height, const char *title);

/* Set the raylib window flags (FLAG_WINDOW_RESIZABLE, FLAG_MSAA_4X_HINT,
 * FLAG_VSYNC_HINT, FLAG_WINDOW_HIGHDPI, etc.) used by the next CC_Init()
 * call. Default is RESIZABLE | MSAA_4X_HINT | VSYNC_HINT. */
void CC_SetWindowFlags(unsigned int raylib_flags);

/* Set the background color used by CC_End() (via ClearBackground). The
 * color applies on every subsequent frame — call again to change it. */
void CC_SetBackground(CC_Color color);

/* Install a custom Clay error handler. If unset, ccompose prints error
 * text to stderr. Must be called BEFORE CC_Init(); Clay bakes the
 * handler into its state on initialization. */
void CC_SetErrorHandler(void (*handler)(CC_ErrorData));

/* Idempotent: safe to call multiple times. First call:
 *   - Creates the raylib window with CC_SetWindow / CC_SetWindowFlags
 *   - Loads the default raylib font into slot 0
 *   - Allocates Clay's arena via Clay_MinMemorySize()
 *   - Calls Clay_Initialize with the stored viewport + error handler
 *   - Installs Raylib_MeasureText as Clay's measure function
 *   - Registers CC_Shutdown with atexit()
 * Subsequent calls are no-ops. */
void CC_Init(void);

/* Unload custom fonts, Clay_Raylib_Close (closes the window), free the
 * arena. Also runs automatically via atexit(), so explicit calls are
 * only needed when you want deterministic teardown order. Safe to call
 * multiple times. */
void CC_Shutdown(void);

/* Returns whether the window is still open (raylib's
 * !WindowShouldClose()). Use as your main-loop condition:
 *
 *     while (CC_Running()) { ... }
 *
 * In headless mode (CCOMPOSE_NO_BACKEND) this always returns true — you
 * have to break out of the loop yourself. */
bool CC_Running(void);

/* Start a new frame. Reads raylib's input state (window size, mouse
 * position, mouse button, scroll wheel, frame time), feeds it into Clay
 * via Clay_SetLayoutDimensions / Clay_SetPointerState /
 * Clay_UpdateScrollContainers, then calls Clay_BeginLayout(). After
 * this, Column/Row/Box/Text macros inside the current block get
 * recorded into Clay's layout. */
void CC_Begin(void);

/* End the current frame. Calls Clay_EndLayout(GetFrameTime()) to get
 * the render command list, then:
 *   - BeginDrawing()
 *   - ClearBackground(CC_SetBackground value)
 *   - Clay_Raylib_Render(commands, <internal font table>)
 *   - EndDrawing()
 *
 * Returns the same command array Clay emitted, in case you want to
 * inspect or post-process it — by the time you see the return value the
 * frame has already been drawn. In headless mode this just returns the
 * commands without drawing anything. */
CC_RenderCommandArray CC_End(void);

/* Save the frame CC_End() just drew to an image file at `path`, for
 * visual tests and bug reports. Call it after CC_End() and before the
 * next CC_Begin(). raylib picks the format from the extension, so use
 * ".png". The image is the window's size in render pixels, which is
 * larger than the layout size on a high DPI display.
 *
 * Returns true when the file was written. Returns false and writes
 * nothing when path is NULL, before CC_Init(), and always in headless
 * mode (CCOMPOSE_NO_BACKEND), where there is no window to read. */
bool CC_Screenshot(const char *path);

/* Run the main loop by repeatedly calling the user-supplied frame
 * function until the window closes. Portable across native and web:
 *
 *     static void frame(void) {
 *         CC_Begin();
 *         Column("Root", ...) { ... }
 *         CC_End();
 *     }
 *
 *     int main(void) {
 *         CC_SetWindow(...);
 *         CC_Init();
 *         CC_RUN_LOOP(frame);
 *         CC_Shutdown();
 *     }
 *
 * Native builds expand to `while (CC_Running()) frame();`. Emscripten
 * builds hand the frame off to `emscripten_set_main_loop` because the
 * browser owns the event loop — a plain while-loop would hang the tab.
 *
 * The frame function must take no arguments and return void. Pass shared
 * state through a file-scope pointer (see examples/demo.c). */
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define CC_RUN_LOOP(frame_fn) emscripten_set_main_loop((frame_fn), 0, 1)
#else
#define CC_RUN_LOOP(frame_fn)                                                  \
  do {                                                                         \
    while (CC_Running())                                                       \
      (frame_fn)();                                                            \
  } while (0)
#endif

/* Set the Clay viewport for headless mode (CCOMPOSE_NO_BACKEND). When
 * the raylib backend is active this is effectively a no-op — CC_Begin
 * reads GetScreenWidth/GetScreenHeight every frame and overwrites
 * whatever you set here. Useful in tests to give Clay a deterministic
 * frame size without opening a real window. */
void CC_SetViewport(float width, float height);

/* Seconds since CC_Init(), for timers and animation without raylib.
 * Returns 0 before CC_Init() and after CC_Shutdown(), and never
 * decreases in between. The raylib backend reads GetTime(). Headless
 * builds read the system clock. */
double CC_Time(void);

/* Seconds between the starts of the last two frames. Returns 0 before
 * the second frame, before CC_Init() and after CC_Shutdown(). The raylib
 * backend reads GetFrameTime(). */
float CC_FrameTime(void);

/* Keep drawing frames for at least `seconds` from now, for animations.
 * ccompose is idle by default: after a frame it waits for input before
 * drawing the next one. 0 or less asks for the next frame only, so an
 * animation calls CC_RequestFrames(0) every frame it runs. A shorter
 * request never cuts a longer one short. ccompose's own animating parts,
 * such as a focused text field, an indeterminate progress, a transition,
 * scroll momentum and a running CC_Spawn task, request frames
 * themselves. */
void CC_RequestFrames(double seconds);

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_CORE_H */
