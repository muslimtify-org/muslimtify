/* ccompose.h — Jetpack-Compose-shaped wrapper around Clay.
 * =========================================================================
 *
 * ccompose gives Clay a declarative, scoped-block UI syntax that reads
 * like Jetpack Compose while staying plain C. Every container opens a
 * real Clay element under the hood; every field you set maps 1:1 onto
 * Clay's own config structs. There is no hidden state, no tree, no
 * runtime allocation per frame.
 *
 * Backend: raylib by default. Build ccompose with
 * -DCCOMPOSE_BACKEND_RAYLIB=OFF for headless mode; the same option is
 * propagated to consumers as CCOMPOSE_NO_BACKEND via the CMake target.
 *
 * This is the umbrella header: it includes every module header under
 * include/ccompose/. Link against libccompose (built from src/) for the
 * implementation, there is no CCOMPOSE_IMPLEMENTATION define.
 *
 * -------------------------------------------------------------------------
 * Minimal usage
 * -------------------------------------------------------------------------
 *
 *   #include "ccompose.h"
 *
 *   int main(void) {
 *       CC_SetWindow(960, 640, "Hello");
 *       CC_Init();
 *       while (CC_Running()) {
 *           CC_Begin();
 *           Column("Root",
 *                  .layout = { .sizing  = { Grow(), Grow() },
 *                              .padding = PadAll(24) },
 *                  .backgroundColor = Color(18, 18, 20, 255)) {
 *               Text("Hello, world!",
 *                    .textColor = Color(255, 255, 255, 255),
 *                    .fontSize  = 32);
 *           }
 *           CC_End();
 *       }
 *       CC_Shutdown();
 *   }
 *
 * -------------------------------------------------------------------------
 * Mental model
 * -------------------------------------------------------------------------
 *
 *   Column("id", .field = value, ...) { children }
 *
 * expands to a `for` loop that runs exactly once. On entry it opens a
 * Clay element, configures it with the `CC_ElementDeclaration` literal
 * you wrote, and runs the block. On exit it closes the element. Every
 * nested Column/Row/Box/Text inside the block becomes a child of that
 * element. No hidden tree — Clay holds the layout state in its arena.
 *
 * Because the macro expands to a loop, you can't `break` out of a block
 * and expect the element to close (the `break` would skip the close
 * step). Use `return`/`goto` from inside a block only with care.
 *
 * -------------------------------------------------------------------------
 * What's in this header
 * -------------------------------------------------------------------------
 *
 *   Type aliases        CC_Decl, CC_TextStyle, CC_RenderCommandArray, ...
 *   Sugar               Fit(), Grow(), Fixed(), Percent(), PadAll(),
 *                       PadSymmetric(), PadOnly(), BorderAll(),
 *                       BorderSymmetric(), BorderOnly(), RadiusAll(),
 *                       RadiusTopBottom(), RadiusLeftRight(), RadiusOnly(),
 *                       Color(), ColorHex(),
 *                       AlignXStart/Center/End, AlignYStart/Center/End,
 *   Lifecycle           CC_Init, CC_Begin, CC_End, CC_Running, CC_Shutdown
 *                       CC_SetWindow, CC_SetWindowFlags, CC_SetBackground,
 *                       CC_SetErrorHandler, CC_LoadFont, CC_SetViewport
 *   Container macros    Column("id", ...), Row("id", ...), Box("id", ...),
 *                       Element(direction, "id", ...)
 *   Text macro          Text("string", ...)
 *   Leaf helpers        HSpacer(), VSpacer(), HDivider(), VDivider()
 *                       (auto-id, safe in loops)
 *   Input               CC_KeyDown, CC_KeyPressed, CC_ShortcutPressed,
 *                       CC_ModsDown, CC_MouseDown, CC_MousePressed,
 *                       CC_MouseDelta, CC_WheelDelta, CC_MouseActive
 *   Draw helpers        CC_FillRect, CC_FillRoundedRect, CC_FillArc,
 *                       CC_StrokeLine, CC_ToRaylibColor
 *   Transitions         DefineTransition(name, dur, .enter = {...}, ...)
 *                       CC_EaseOut, CC_Linear, CC_EaseIn, CC_EaseInOut
 *
 * -------------------------------------------------------------------------
 * Transitions
 * -------------------------------------------------------------------------
 *
 * Declare reusable transition presets at file scope with DefineTransition:
 *
 *   DefineTransition(sidebar_anim, 0.4f,
 *       .enter = { .slideX = -240, .fade = true },
 *       .exit  = { .slideX = -240, .fade = true },
 *   );
 *
 * Reference in any container (note the parentheses — it's a function call):
 *
 *   Column("Sidebar", .transition = sidebar_anim(),
 *          .layout = { .sizing = { Fixed(240), Grow() } }) { ... }
 *
 * High-level presets (.slideX, .slideY, .fade) and raw Clay properties
 * (.backgroundColor, .overlayColor, .borderColor, .borderWidth) can be
 * mixed. Properties bitmask is auto-inferred unless you set .properties
 * explicitly.
 *
 * Built-in easings: CC_EaseOut (default), CC_Linear, CC_EaseIn,
 * CC_EaseInOut. Pass a custom handler via .handler = my_easing_fn.
 */

#ifndef CCOMPOSE_H
#define CCOMPOSE_H

#include "ccompose/button.h"
#include "ccompose/core.h"
#include "ccompose/draw.h"
#include "ccompose/element.h"
#include "ccompose/image.h"
#include "ccompose/input.h"
#include "ccompose/leaf.h"
#include "ccompose/popup.h"
#include "ccompose/progress.h"
#include "ccompose/scroll.h"
#include "ccompose/shadow.h"
#include "ccompose/stepper.h"
#include "ccompose/sugar.h"
#include "ccompose/task.h"
#include "ccompose/text.h"
#include "ccompose/text_input.h"
#include "ccompose/toast.h"
#include "ccompose/toggle.h"
#include "ccompose/transition.h"
#include "ccompose/types.h"

#endif /* CCOMPOSE_H */
