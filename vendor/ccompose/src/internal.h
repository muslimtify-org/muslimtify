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

#ifndef CCOMPOSE_NO_BACKEND
#define CC_MAX_FONTS 16
extern Font cc__fonts[CC_MAX_FONTS];
extern int cc__font_count;
#endif

/* ---------- task.c ---------- */

/* Run the done callbacks of finished tasks. Called by CC_Begin. */
void cc__task_poll(void);
/* Cancel every task and stop the workers. Called by CC_Shutdown. */
void cc__task_shutdown(void);

/* ---------- intern.c ---------- */

void cc__intern_shutdown(void);

/* ---------- clay_impl.c ----------
 * Window, input and drawing glue. Lives next to the raylib renderer,
 * whose functions are file-local to the TU that includes it. */

#ifndef CCOMPOSE_NO_BACKEND
void cc__backend_init(void);
void cc__backend_after_clay_init(void);
void cc__backend_begin_frame(void);
void cc__backend_end_frame(Clay_RenderCommandArray commands);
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

#endif /* CCOMPOSE_INTERNAL_H */
