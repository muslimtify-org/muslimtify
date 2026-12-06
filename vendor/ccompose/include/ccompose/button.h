/* ccompose/button.h: Button, CC_Hovered, CC_Clicked and pointer queries.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_BUTTON_H
#define CCOMPOSE_BUTTON_H

#include "ccompose/element.h"

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Button + pointer interaction
 * =========================================================================
 *
 * Clay tracks pointer state against the previous frame's layout —
 * ccompose feeds it from inside CC_Begin(). Three pieces sit on top:
 *
 *   CC_Hovered("id")   — true while the mouse is over the element.
 *   CC_Clicked("id")   — true on the frame the left mouse button was
 *                        pressed while hovering that element.
 *   Button("id", ...)  — scoped block, same shape as Row/Column/Box,
 *                        opens a CLAY_LEFT_TO_RIGHT element. While the
 *                        pointer is over it, the background alpha is
 *                        multiplied by CC_BUTTON_HOVER_ALPHA, or by
 *                        CC_BUTTON_PRESS_ALPHA while the left button
 *                        is held. Nothing else is injected. For an
 *                        element with no feedback, use Row.
 *
 * Typical pattern:
 *
 *     if (CC_Clicked("Save")) save_file();
 *
 *     Button("Save",
 *            .layout = { .padding        = PadAll(12),
 *                        .childAlignment = { .x = AlignXCenter(),
 *                                            .y = AlignYCenter() } },
 *            .backgroundColor = Color( 40, 100, 200, 255),
 *            .cornerRadius    = RadiusAll(8)) {
 *         Text("Save",
 *              .textColor = Color(255, 255, 255, 255),
 *              .fontSize  = 16);
 *     }
 *
 * A background with alpha 0 has nothing to scale, so a transparent
 * "ghost" button still needs its own swap:
 *
 *     .backgroundColor = CC_Hovered("Ghost") ? COLOR_HOVER
 *                                            : COLOR_TRANSPARENT
 *
 * CC_Clicked / CC_Hovered can be queried before or after the Button
 * block in the same frame. The first frame a button becomes visible it
 * will not register a hover until the next CC_Begin tick, because
 * Clay's pointer check runs against the previous frame's layout.
 *
 * The id passed to Button / CC_Hovered / CC_Clicked is hashed at
 * runtime via CC_SID. For indexed ids (e.g. list rows), pass
 * CC_IdI("row", i), or CC_IdF("row.%d", i) for any printf format.
 * ccompose interns the result, so there is no buffer to manage.
 *
 * In headless mode (CCOMPOSE_NO_BACKEND) there is no input source, so
 * CC__MousePressedThisFrame() returns false and CC_Clicked() is
 * always false. CC_Hovered() still works against whatever pointer
 * state you push via Clay_SetPointerState(), which is useful in tests.
 */

/* Internal — returns true on the frame the primary mouse button
 * transitioned from up to down. Backed by IsMouseButtonPressed() with
 * the raylib backend, always false in headless mode. Exposed only so
 * the CC_Clicked macro can reference it; prefer CC_Clicked in user
 * code. */
bool CC__MousePressedThisFrame(void);

/* True while the cursor is over the element with the given id.
 * Thin wrapper around CC_PointerOver(CC_SID(CC__Str(id))). */
#define CC_Hovered(id) CC_PointerOver(CC_SID(CC__Str(id)))

/* CC_GetElementData for a string id: the element's bounding box from the
 * last finished layout, and whether it exists. Same id rules as
 * CC_Hovered. */
#define CC_ElementDataOf(id) CC_GetElementData(CC_SID(CC__Str(id)))

/* True on the single frame the user clicks (left mouse press) while
 * hovering the element with the given id. Short-circuits on the mouse
 * check so the Clay id hash is only computed on press frames. */
#define CC_Clicked(id) (CC__MousePressedThisFrame() && CC_Hovered(id))

/* Alpha multipliers Button applies to its background while hovered and
 * while hovered with the left button held. Define either before
 * including this header, or with -D, to override. */
#ifndef CC_BUTTON_HOVER_ALPHA
#define CC_BUTTON_HOVER_ALPHA 0.85f
#endif
#ifndef CC_BUTTON_PRESS_ALPHA
#define CC_BUTTON_PRESS_ALPHA 0.70f
#endif

/* Opens a CLAY_LEFT_TO_RIGHT element like CC_OpenElement, scaling
 * decl.backgroundColor.a by the factors above from Clay's pointer
 * state. The runtime hook the Button macro expands into. */
CC_Scope CC_OpenButton(CC_String id, CC_ElementDeclaration decl);

#define CC_BUTTON_IMPL_(scope, id_string, ...)                                 \
  for (CC_Scope scope =                                                        \
           CC_OpenButton((id_string), (CC_ElementDeclaration){__VA_ARGS__});   \
       scope.active; CC_CloseScope(&scope))

/* Button — scoped block for clickable elements. LEFT_TO_RIGHT children
 * and every CC_ElementDeclaration field, like Row, plus the default
 * hover and press alpha feedback. Give it a non-empty id so
 * CC_Hovered / CC_Clicked have something to target. The feedback
 * itself also works with id == "". */
#define Button(id_literal, ...)                                                \
  CC_BUTTON_IMPL_(CC_SCOPE_NAME_(__COUNTER__), CC__Str(id_literal), __VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_BUTTON_H */
