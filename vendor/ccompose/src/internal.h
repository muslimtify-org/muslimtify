/* internal.h: state and helpers shared between ccompose's source files.
 * Private to src/, never installed. Every name here is cc__ prefixed and
 * hidden from the library's exported symbols by C_VISIBILITY_PRESET. */

#ifndef CCOMPOSE_INTERNAL_H
#define CCOMPOSE_INTERNAL_H

#include "ccompose.h"

/* ---------- core.c ---------- */

extern bool cc__initialized;
extern Clay_Dimensions cc__viewport;
extern CC_Color cc__background_color;

#ifndef CCOMPOSE_NO_BACKEND
extern int cc__window_width;
extern int cc__window_height;
extern const char *cc__window_title;
extern unsigned int cc__window_flags;
#endif

/* ---------- font.c ---------- */

extern CC_Color cc__font_global_color;
extern int cc__font_global_id;
extern int cc__font_global_size;

/* For each font id below count, raise want[id] to the largest fontSize any
 * text command in commands draws with it, rounded up to a multiple of 16 and
 * capped at CC_FONT_MAX_ATLAS_SIZE. The caller zeroes want. Ids at or past
 * count are ignored. */
void cc__font_wanted_sizes(Clay_RenderCommandArray commands, int *want,
                           int count);

#ifndef CCOMPOSE_NO_BACKEND
#define CC_MAX_FONTS 16
extern Font cc__fonts[CC_MAX_FONTS];
extern int cc__font_count;
/* Reload fonts drawn larger than their atlas. Returns true if any changed. */
bool cc__font_grow(Clay_RenderCommandArray commands);
void cc__font_free_paths(void);
#endif

/* ---------- task.c ---------- */

/* Run the done callbacks of finished tasks. Called by CC_Begin. Returns
 * true while any task slot is in use or a done callback ran. */
bool cc__task_poll(void);
/* Cancel every task and stop the workers. Called by CC_Shutdown. */
void cc__task_shutdown(void);

/* ---------- intern.c ---------- */

void cc__intern_shutdown(void);

/* ---------- toast.c ---------- */

void cc__toast_shutdown(void);

/* ---------- clay_impl.c ----------
 * Window, input and drawing glue. Lives next to the raylib renderer,
 * whose functions are file-local to the TU that includes it. */

/* Each corner clamped to [0, min(width, height) / 2], as CSS does, so an
 * oversized radius such as RadiusAll(999) draws a pill. */
Clay_CornerRadius cc__clamp_corners(Clay_CornerRadius r, float width,
                                    float height);

/* Outline of a box with per-corner radii as a triangle fan for raylib's
 * DrawTriangleFan, written as x, y pairs into xy: the centre, then the
 * perimeter counter-clockwise on screen (y down) from the top of the
 * top-left corner, then the first perimeter point again. A rounded corner
 * adds segments + 1 points, a square one adds 1, so xy needs room for
 * 2 * (2 + 4 * (segments + 1)) floats. Radii must already be clamped.
 * Returns the number of points. */
int cc__rounded_rect_fan(float x, float y, float w, float h,
                         Clay_CornerRadius r, int segments, float *xy);

/* ---------- core.c / clay_impl.c ---------- */

/* Set by CC_End: whether the next frame should draw without waiting for
 * input. */
extern bool cc__redraw_wanted;
/* True while a Clay transition runs or a scroll container has momentum. */
bool cc__clay_animating(void);

#ifndef CCOMPOSE_NO_BACKEND
/* Fill a box with per-corner radii using the renderer's own fill. */
void cc__fill_box(Clay_BoundingBox bb, Clay_CornerRadius r, Clay_Color c);
void cc__backend_init(void);
void cc__backend_after_clay_init(void);
void cc__backend_begin_frame(void);
void cc__backend_end_frame(Clay_RenderCommandArray commands, bool redraw);
void cc__backend_shutdown(void);
#else
void cc__headless_after_clay_init(void);
#endif

/* ---------- per-frame pools, reset by CC_Begin ---------- */

void cc__element_reset(void);
void cc__shadow_reset(void);
#ifndef CCOMPOSE_NO_BACKEND
void cc__draw_reset(void);
void cc__image_reset(void);
void cc__progress_reset(void);
#endif

/* ---------- element.c ---------- */

/* Call before opening a child. Returns true when it opened a Box layer
 * the caller must close after closing the child. */
bool cc__layer_begin(void);
void cc__push_parent(bool box, const Clay_ElementDeclaration *decl);
void cc__open_element_with_id(CC_String id);
/* Open, configure and close a childless element, outside any Box layer. */
void cc__bare_leaf(CC_LayoutDirection dir, CC_ElementDeclaration decl);
/* cc__bare_leaf wrapped in a Box layer when the parent needs one. */
void cc__leaf(CC_LayoutDirection dir, CC_ElementDeclaration decl);
/* fallback when axis is the zero value (Fit with no bounds). */
CC_SizingAxis cc__axis_or(CC_SizingAxis axis, CC_SizingAxis fallback);

/* ---------- popup.c ---------- */

/* Close any open popup and clear the dropdown highlight. Called by
 * CC_Shutdown. */
void cc__popup_reset(void);
/* Escape closes the open popup. Returns true when it closed one. */
bool cc__popup_key(CC_Key key);
/* Up, Down, Home and End move the dropdown highlight within
 * [0, count - 1]. Enter sets *selected to it, closes the popup and
 * returns true. */
bool cc__dropdown_key(CC_Key key, int count, int *selected);
int cc__dropdown_highlight(void);

/* Left and Right move the date picker highlight a day, Up and Down a
 * week, Page Up and Page Down a month with the day clamped to the
 * month's length. Enter sets *date to it, closes the popup and returns
 * true. */
bool cc__datepicker_key(CC_Key key, CC_Date *date);
CC_Date cc__datepicker_highlight(void);

#endif /* CCOMPOSE_INTERNAL_H */
