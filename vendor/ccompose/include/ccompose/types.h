/* ccompose/types.h: Type aliases onto Clay, string interning and element ids.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_TYPES_H
#define CCOMPOSE_TYPES_H

#include "clay.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef CCOMPOSE_NO_BACKEND
/* When the raylib backend is active, raylib.h is exposed from the public
 * header so user code can freely use raylib types (Vector2, Font, FLAG_*)
 * alongside ccompose macros without a separate include. */
#include "raylib.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Type aliases
 * =========================================================================
 *
 * These are all straightforward typedefs of the underlying Clay types —
 * use either spelling interchangeably. They exist so ccompose code can
 * have a consistent CC_ prefix for its own types without introducing any
 * new concepts. For example:
 *
 *     CC_RenderCommandArray commands = CC_End();
 *     for (int32_t i = 0; i < commands.length; ++i) {
 *         CC_RenderCommand *cmd = CC_RenderCommandArray_Get(&commands, i);
 *         // cmd->commandType is one of CLAY_RENDER_COMMAND_TYPE_*
 *     }
 */

/* Each CC_ name below is a plain `#define` onto the matching Clay_
 * symbol, so the two spellings are interchangeable everywhere — in
 * declarations, casts, designated initializers, sizeof, etc. */

/* Short legacy aliases. */
#define CC_Decl Clay_ElementDeclaration     /* element config struct */
#define CC_TextStyle Clay_TextElementConfig /* text config struct    */

/* Element / layout types. */
#define CC_ElementDeclaration Clay_ElementDeclaration
#define CC_LayoutConfig Clay_LayoutConfig
#define CC_LayoutDirection Clay_LayoutDirection
#define CC_LEFT_TO_RIGHT CLAY_LEFT_TO_RIGHT
#define CC_TOP_TO_BOTTOM CLAY_TOP_TO_BOTTOM
#define CC_Sizing Clay_Sizing
#define CC_SizingAxis Clay_SizingAxis
#define CC_SizingType Clay__SizingType
#define CC_SIZING_TYPE_FIT CLAY__SIZING_TYPE_FIT
#define CC_SIZING_TYPE_GROW CLAY__SIZING_TYPE_GROW
#define CC_SIZING_TYPE_PERCENT CLAY__SIZING_TYPE_PERCENT
#define CC_SIZING_TYPE_FIXED CLAY__SIZING_TYPE_FIXED
#define CC_Padding Clay_Padding
#define CC_CornerRadius Clay_CornerRadius
#define CC_ChildAlignment Clay_ChildAlignment
#define CC_LayoutAlignmentX Clay_LayoutAlignmentX
#define CC_ALIGN_X_LEFT CLAY_ALIGN_X_LEFT
#define CC_ALIGN_X_RIGHT CLAY_ALIGN_X_RIGHT
#define CC_ALIGN_X_CENTER CLAY_ALIGN_X_CENTER
#define CC_LayoutAlignmentY Clay_LayoutAlignmentY
#define CC_ALIGN_Y_TOP CLAY_ALIGN_Y_TOP
#define CC_ALIGN_Y_BOTTOM CLAY_ALIGN_Y_BOTTOM
#define CC_ALIGN_Y_CENTER CLAY_ALIGN_Y_CENTER
#define CC_TEXT_WRAP_WORDS CLAY_TEXT_WRAP_WORDS
#define CC_TEXT_WRAP_NEWLINES CLAY_TEXT_WRAP_NEWLINES
#define CC_TEXT_WRAP_NONE CLAY_TEXT_WRAP_NONE
#define CC_TextElementConfigWrapMode Clay_TextElementConfigWrapMode
#define CC_TextAlignment Clay_TextAlignment
#define CC_TEXT_ALIGN_LEFT CLAY_TEXT_ALIGN_LEFT
#define CC_TEXT_ALIGN_CENTER CLAY_TEXT_ALIGN_CENTER
#define CC_TEXT_ALIGN_RIGHT CLAY_TEXT_ALIGN_RIGHT
#define CC_BoundingBox Clay_BoundingBox

/* Per-feature config structs (the designated-initializer fields on
 * CC_ElementDeclaration). */
#define CC_ImageElementConfig Clay_ImageElementConfig
#define CC_FloatingElementConfig Clay_FloatingElementConfig
#define CC_FloatingAttachToElement Clay_FloatingAttachToElement
#define CC_ATTACH_TO_NONE CLAY_ATTACH_TO_NONE
#define CC_ATTACH_TO_PARENT CLAY_ATTACH_TO_PARENT
#define CC_ATTACH_TO_ELEMENT_WITH_ID CLAY_ATTACH_TO_ELEMENT_WITH_ID
#define CC_ATTACH_TO_ROOT CLAY_ATTACH_TO_ROOT
#define CC_ATTACH_POINT_LEFT_TOP CLAY_ATTACH_POINT_LEFT_TOP
#define CC_ATTACH_POINT_LEFT_CENTER CLAY_ATTACH_POINT_LEFT_CENTER
#define CC_ATTACH_POINT_LEFT_BOTTOM CLAY_ATTACH_POINT_LEFT_BOTTOM
#define CC_ATTACH_POINT_CENTER_TOP CLAY_ATTACH_POINT_CENTER_TOP
#define CC_ATTACH_POINT_CENTER_CENTER CLAY_ATTACH_POINT_CENTER_CENTER
#define CC_ATTACH_POINT_CENTER_BOTTOM CLAY_ATTACH_POINT_CENTER_BOTTOM
#define CC_ATTACH_POINT_RIGHT_TOP CLAY_ATTACH_POINT_RIGHT_TOP
#define CC_ATTACH_POINT_RIGHT_CENTER CLAY_ATTACH_POINT_RIGHT_CENTER
#define CC_ATTACH_POINT_RIGHT_BOTTOM CLAY_ATTACH_POINT_RIGHT_BOTTOM
#define CC_PointerCaptureMode Clay_PointerCaptureMode
#define CC_POINTER_CAPTURE_MODE_CAPTURE CLAY_POINTER_CAPTURE_MODE_CAPTURE
#define CC_POINTER_CAPTURE_MODE_PASSTHROUGH                                    \
  CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH
#define CC_ClipElementConfig Clay_ClipElementConfig
#define CC_AspectRatioElementConfig Clay_AspectRatioElementConfig
#define CC_BorderElementConfig Clay_BorderElementConfig
#define CC_BorderWidth Clay_BorderWidth
#define CC_CustomElementConfig Clay_CustomElementConfig
#define CC_TextElementConfig Clay_TextElementConfig

/* Primitive / value types. */
#define CC_Color Clay_Color             /* {r, g, b, a} 0–255 */
#define CC_String Clay_String           /* {chars, length}    */
#define CC_Dimensions Clay_Dimensions   /* {width, height}    */
#define CC_Vector2 Clay_Vector2         /* {x, y} floats      */
#define CC_ElementId Clay_ElementId     /* hashed element id  */
#define CC_ErrorData Clay_ErrorData     /* error callback data*/
#define CC_ElementData Clay_ElementData /* {boundingBox, found}      */

/* Layout of an element from the last finished layout, by hashed id. Use
 * CC_ElementDataOf("id") for a string id. .found is false when no element
 * with that id was declared. */
#define CC_GetElementData Clay_GetElementData

/* Intern runtime strings into permanent immutable storage so Clay can
 * safely use the static-string fast path. */
CC_String CC_StrIntern(const char *s);

/* Internal: wraps a C string into an interned CC_String.
 * Used by container/text macros — not part of the public API. */
#define CC__Str(s) CC_StrIntern(s)

/* Format an id like printf and intern it. The result stays valid until
 * CC_Shutdown(), so pass it to any id-taking widget without managing a
 * buffer:
 *
 *     for (int i = 0; i < 7; ++i) {
 *         if (CC_Clicked(CC_IdF("week.day%d", i))) pick(i);
 *         Button(CC_IdF("week.day%d", i), ...) { ... }
 *     }
 *
 * Every distinct id is kept until CC_Shutdown(), so format ids from a
 * bounded set (indices, keys), not from values that change every frame. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 1, 2)))
#endif
const char *CC_IdF(const char *fmt, ...);

/* Indexed id: the interned string "label[index]", for list rows and grid
 * cells, e.g. Button(CC_IdI("row", i), ...) with CC_Clicked(CC_IdI("row",
 * i)). It is a string id, so it does not match CC_IDI("row", i), which
 * hashes the pair differently. */
#define CC_IdI(label, index) CC_IdF("%s[%d]", (label), (int)(index))

/* Render command types returned by CC_End(). */
#define CC_RenderCommand Clay_RenderCommand
#define CC_RenderCommandArray Clay_RenderCommandArray
#define CC_RenderCommandArray_Get Clay_RenderCommandArray_Get
#define CC_RENDER_COMMAND_TYPE_CUSTOM CLAY_RENDER_COMMAND_TYPE_CUSTOM

/* Transition types. */
#define CC_TransitionElementConfig Clay_TransitionElementConfig
#define CC_TransitionData Clay_TransitionData
#define CC_TransitionArgs Clay_TransitionCallbackArguments
#define CC_TransitionProperty Clay_TransitionProperty
#define CC_TransitionState Clay_TransitionState
#define CC_TransitionEnterTrigger Clay_TransitionEnterTriggerType
#define CC_TransitionExitTrigger Clay_TransitionExitTriggerType
#define CC_TransitionInteraction Clay_TransitionInteractionHandlingType
#define CC_ExitTransitionOrdering Clay_ExitTransitionSiblingOrdering

/* Transition property flags — bitmask of what to animate. */
#define CC_TRANSITION_PROPERTY_NONE CLAY_TRANSITION_PROPERTY_NONE
#define CC_TRANSITION_PROPERTY_X CLAY_TRANSITION_PROPERTY_X
#define CC_TRANSITION_PROPERTY_Y CLAY_TRANSITION_PROPERTY_Y
#define CC_TRANSITION_PROPERTY_POSITION CLAY_TRANSITION_PROPERTY_POSITION
#define CC_TRANSITION_PROPERTY_WIDTH CLAY_TRANSITION_PROPERTY_WIDTH
#define CC_TRANSITION_PROPERTY_HEIGHT CLAY_TRANSITION_PROPERTY_HEIGHT
#define CC_TRANSITION_PROPERTY_DIMENSIONS CLAY_TRANSITION_PROPERTY_DIMENSIONS
#define CC_TRANSITION_PROPERTY_BOUNDING_BOX                                    \
  CLAY_TRANSITION_PROPERTY_BOUNDING_BOX
#define CC_TRANSITION_PROPERTY_BACKGROUND_COLOR                                \
  CLAY_TRANSITION_PROPERTY_BACKGROUND_COLOR
#define CC_TRANSITION_PROPERTY_OVERLAY_COLOR                                   \
  CLAY_TRANSITION_PROPERTY_OVERLAY_COLOR
#define CC_TRANSITION_PROPERTY_CORNER_RADIUS                                   \
  CLAY_TRANSITION_PROPERTY_CORNER_RADIUS
#define CC_TRANSITION_PROPERTY_BORDER_COLOR                                    \
  CLAY_TRANSITION_PROPERTY_BORDER_COLOR
#define CC_TRANSITION_PROPERTY_BORDER_WIDTH                                    \
  CLAY_TRANSITION_PROPERTY_BORDER_WIDTH
#define CC_TRANSITION_PROPERTY_BORDER CLAY_TRANSITION_PROPERTY_BORDER

/* Transition state enum values. */
#define CC_TRANSITION_STATE_IDLE CLAY_TRANSITION_STATE_IDLE
#define CC_TRANSITION_STATE_ENTERING CLAY_TRANSITION_STATE_ENTERING
#define CC_TRANSITION_STATE_TRANSITIONING CLAY_TRANSITION_STATE_TRANSITIONING
#define CC_TRANSITION_STATE_EXITING CLAY_TRANSITION_STATE_EXITING

/* Enter trigger types. */
#define CC_TRANSITION_ENTER_SKIP_ON_FIRST_PARENT_FRAME                         \
  CLAY_TRANSITION_ENTER_SKIP_ON_FIRST_PARENT_FRAME
#define CC_TRANSITION_ENTER_TRIGGER_ON_FIRST_PARENT_FRAME                      \
  CLAY_TRANSITION_ENTER_TRIGGER_ON_FIRST_PARENT_FRAME

/* Exit trigger types. */
#define CC_TRANSITION_EXIT_SKIP_WHEN_PARENT_EXITS                              \
  CLAY_TRANSITION_EXIT_SKIP_WHEN_PARENT_EXITS
#define CC_TRANSITION_EXIT_TRIGGER_WHEN_PARENT_EXITS                           \
  CLAY_TRANSITION_EXIT_TRIGGER_WHEN_PARENT_EXITS

/* Interaction handling during transitions. */
#define CC_TRANSITION_DISABLE_INTERACTIONS_WHILE_TRANSITIONING_POSITION        \
  CLAY_TRANSITION_DISABLE_INTERACTIONS_WHILE_TRANSITIONING_POSITION
#define CC_TRANSITION_ALLOW_INTERACTIONS_WHILE_TRANSITIONING_POSITION          \
  CLAY_TRANSITION_ALLOW_INTERACTIONS_WHILE_TRANSITIONING_POSITION

/* Exit transition sibling ordering. */
#define CC_EXIT_TRANSITION_ORDERING_UNDERNEATH_SIBLINGS                        \
  CLAY_EXIT_TRANSITION_ORDERING_UNDERNEATH_SIBLINGS
#define CC_EXIT_TRANSITION_ORDERING_NATURAL_ORDER                              \
  CLAY_EXIT_TRANSITION_ORDERING_NATURAL_ORDER
#define CC_EXIT_TRANSITION_ORDERING_ABOVE_SIBLINGS                             \
  CLAY_EXIT_TRANSITION_ORDERING_ABOVE_SIBLINGS

/* Pointer / hit-test function used by CC_Hovered. */
#define CC_PointerOver Clay_PointerOver

/* Runtime string-id constructor from a CC_String. */
#define CC_SID CLAY_SID

/* Index-offset element id — hash a (label, index) pair into a unique
 * CC_ElementId. Useful for list rows and grid cells without having to
 * snprintf a unique string per iteration:
 *
 *     for (int i = 0; i < count; ++i) {
 *         if (Clay_PointerOver(CC_IDI("row", i))) ...;
 *     }
 *
 * The label must be a string literal (uses CLAY_STRING). */
#define CC_IDI(label, index) CLAY_IDI(label, index)

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_TYPES_H */
