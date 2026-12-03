/* ccompose/leaf.h: Spacer and Divider layout leaves.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_LEAF_H
#define CCOMPOSE_LEAF_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Spacer / Divider — layout leaves
 * =========================================================================
 *
 * These are leaf calls (no block, no id). Internally they open an anonymous
 * Clay element, configure it and close it in one call — so they are safe to
 * use in loops.
 *
 *     Row("Toolbar"){
 *         Text("File", ...);
 *         HSpacer();
 *         Text("Edit", ...);
 *     }
 *
 *     Column("Menu"){
 *         Text("Item A", ...);
 *         HDivider();
 *         HDivider(.thickness = 2, .color = Color(0x33, 0x33, 0x33, 0xff));
 *         Text("Item B", ...);
 *     }
 */
typedef struct {
  float length;    /* size along the divider's flow axis (width for HDivider,
                      height for VDivider). 0 = Grow() — fill the cross-axis. */
  float thickness; /* size across the divider's flow axis. Default 1px. */
  CC_Color color;  /* defaults to the global font color when {0,0,0,0}. */
} CC_DividerOpts;

/* Spacer opts — both axes default to Fit() (zero-initialized SizingAxis is
 * FIT since CLAY__SIZING_TYPE_FIT == 0). Override either axis with any sugar
 * helper:
 *
 *     Spacer(.width = Grow());                // flexible horizontal spacer
 *     Spacer(.height = Fixed(12));            // 12px vertical gap
 *     Spacer(.width = Grow(), .height = Grow()); // grow on both axes
 */
typedef struct {
  Clay_SizingAxis width;
  Clay_SizingAxis height;
} CC_SpacerOpts;

void CC_HSpacer(void); /* grows on width  — flexible gap inside a Row */
void CC_VSpacer(void); /* grows on height — flexible gap inside a Column */
void CC_Spacer(CC_SpacerOpts opts);
void CC_HDivider(CC_DividerOpts opts);
void CC_VDivider(CC_DividerOpts opts);

#define HSpacer() CC_HSpacer()
#define VSpacer() CC_VSpacer()
#define Spacer(...) CC_Spacer((CC_SpacerOpts){__VA_ARGS__})
#define HDivider(...) CC_HDivider((CC_DividerOpts){__VA_ARGS__})
#define VDivider(...) CC_VDivider((CC_DividerOpts){__VA_ARGS__})

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_LEAF_H */
