/* toast.c: CC_ShowToast and CC_Toast. */

#include "internal.h"

#include <stdio.h>

static char cc__toast_text[256];
static double cc__toast_until = 0.0;

void cc__toast_shutdown(void) {
  cc__toast_text[0] = '\0';
  cc__toast_until = 0.0;
}

void CC_ShowToast(const char *message, double seconds) {
  if (message == NULL) {
    cc__toast_shutdown();
    return;
  }
  int n = snprintf(cc__toast_text, sizeof cc__toast_text, "%s", message);
  if (n >= (int)sizeof cc__toast_text) {
    /* Cut at a character boundary, not inside a UTF-8 sequence. The first
     * dropped byte is message[end]. While it continues a character, that
     * character's earlier bytes go too. */
    size_t end = sizeof cc__toast_text - 1;
    while (end > 0 && ((unsigned char)message[end] & 0xC0) == 0x80)
      end--;
    cc__toast_text[end] = '\0';
  }
  cc__toast_until = CC_Time() + (seconds > 0.0 ? seconds : 3.0);
  CC_RequestFrames(0);
}

bool CC_Toast(CC_ToastOpts opts) {
  double now = CC_Time();
  if (now >= cc__toast_until)
    return false;
  /* vibekit: draws every frame while showing. Upgrade path: a timed wake
   * in the backend, so only the expiry frame is drawn. */
  CC_RequestFrames(cc__toast_until - now);

  CC_Padding pad = opts.padding;
  if (pad.left == 0 && pad.right == 0 && pad.top == 0 && pad.bottom == 0)
    pad = (CC_Padding){16, 16, 10, 10};
  CC_CornerRadius r = opts.cornerRadius;
  if (r.topLeft == 0 && r.topRight == 0 && r.bottomLeft == 0 &&
      r.bottomRight == 0)
    r = (CC_CornerRadius){8, 8, 8, 8};
  CC_Color bg = opts.backgroundColor.a == 0 ? (CC_Color){40, 40, 40, 230}
                                            : opts.backgroundColor;
  CC_Color fg =
      opts.textColor.a == 0 ? (CC_Color){255, 255, 255, 255} : opts.textColor;

  Clay__OpenElement();
  Clay__ConfigureOpenElement((CC_ElementDeclaration){
      .layout = {.padding = pad,
                 .childAlignment = {.x = CLAY_ALIGN_X_CENTER,
                                    .y = CLAY_ALIGN_Y_CENTER}},
      .backgroundColor = bg,
      .cornerRadius = r,
      .floating = {.attachTo = CLAY_ATTACH_TO_ROOT,
                   .attachPoints = {.element = CLAY_ATTACH_POINT_CENTER_BOTTOM,
                                    .parent = CLAY_ATTACH_POINT_CENTER_BOTTOM},
                   .offset = {0, -(opts.bottom > 0.0f ? opts.bottom : 24.0f)},
                   .zIndex = opts.zIndex != 0 ? opts.zIndex : 100}});
  Text(cc__toast_text, .textColor = fg, .fontId = opts.fontId,
       .fontSize = opts.fontSize);
  Clay__CloseElement();
  return true;
}
