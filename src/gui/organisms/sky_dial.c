#include "organisms/sky_dial.h"
#include "astro/astro.h"
#include "atoms/atoms.h"
#include "organisms/sky_dial_shader.h"
#include <ccompose.h>
#include <math.h>
#include <raylib.h>
#include <rlgl.h>

enum { SAMPLES = 96, SAMPLE_STEP = 900, PRAYERS = 5 };
static const float RING_W = 8.0f;
static const float RING_FRAC = 0.40f;
// Labels sit LABEL_OUT outside the dial's edge at every size, as they do at the design size of 470.
static const float LABEL_OUT = 44.0f, LABEL_W = 140.0f, LABEL_H = 32.0f;

// Space the labels need around the dial square, per side, at the theme's text scale.
static float margin_x(const Theme *t) {
  return (LABEL_OUT + LABEL_W / 2) * t->text_scale;
}

static float margin_y(const Theme *t) {
  return (LABEL_OUT + LABEL_H) * t->text_scale;
}

float sky_dial_fit(const Theme *t, float w, float h) {
  float by_w = w - 2 * margin_x(t);
  float by_h = h - 2 * margin_y(t);
  return by_w < by_h ? by_w : by_h;
}

typedef enum {
  U_SIZE,
  U_TIME,
  U_NOW,
  U_SUN_ALT,
  U_PRAYER_AT,
  U_NEXT,
  U_RING_R,
  U_RING_W,
  C_SURFACE,
  C_BORDER,
  C_PRIMARY,
  C_ON_SURFACE,
  C_ERROR,
  C_FRAME,
  C_FRAME_SHADE,
  C_GASKET,
  C_BOLT,
  U_COUNT
} Uniform;

static const char *const UNIFORM_NAMES[U_COUNT] = {
    "u_size",
    "u_time",
    "u_now",
    "u_sun_alt",
    "u_prayer_at",
    "u_next",
    "u_ring_r",
    "u_ring_w",
    "c_surface",
    "c_border",
    "c_primary",
    "c_on_surface",
    "c_error",
    "c_frame",
    "c_frame_shade",
    "c_gasket",
    "c_bolt",
};

typedef struct {
  float sun_alt[SAMPLES];
  float prayer_at[PRAYERS];
  float now_min;
  int next;
  const Palette *space;
  const Palette *ui; // the active theme, for the window frame
} DialFrame;

static Shader shader;
static Texture2D white;
static int loc[U_COUNT];
static bool ready;
static DialFrame frame;

bool sky_dial_init(void) {
  shader = LoadShaderFromMemory(NULL, SKY_DIAL_FS);
  // rlgl's own 1x1 white texture, so the quad carries real 0..1 texcoords.
  white = (Texture2D){
      .id = rlGetTextureIdDefault(),
      .width = 1,
      .height = 1,
      .mipmaps = 1,
      .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
  };
  ready = shader.id != rlGetShaderIdDefault() && white.id != 0;
  for (size_t i = 0; i < U_COUNT; i++) {
    loc[i] = GetShaderLocation(shader, UNIFORM_NAMES[i]);
  }
  return ready;
}

bool sky_dial_ok(void) {
  return ready;
}

void sky_dial_shutdown(void) {
  if (shader.id != rlGetShaderIdDefault()) {
    UnloadShader(shader);
  }
  ready = false;
}

static void set_color(Uniform u, CC_Color c) {
  float v[4] = {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f};
  SetShaderValue(shader, loc[u], v, SHADER_UNIFORM_VEC4);
}

static void set_float(Uniform u, float v) {
  SetShaderValue(shader, loc[u], &v, SHADER_UNIFORM_FLOAT);
}

static void paint_dial(CC_BoundingBox bb, void *user) {
  const DialFrame *f = user;
  if (!ready) {
    return;
  }
  float size = fminf(bb.width, bb.height);
  float dims[2] = {bb.width, bb.height};
  BeginShaderMode(shader);
  SetShaderValue(shader, loc[U_SIZE], dims, SHADER_UNIFORM_VEC2);
  set_float(U_TIME, (float)GetTime());
  set_float(U_NOW, f->now_min);
  SetShaderValueV(shader, loc[U_SUN_ALT], f->sun_alt, SHADER_UNIFORM_FLOAT, SAMPLES);
  SetShaderValueV(shader, loc[U_PRAYER_AT], f->prayer_at, SHADER_UNIFORM_FLOAT, PRAYERS);
  SetShaderValue(shader, loc[U_NEXT], &f->next, SHADER_UNIFORM_INT);
  set_float(U_RING_R, RING_FRAC * size);
  set_float(U_RING_W, RING_W);
  set_color(C_SURFACE, f->space->surface);
  set_color(C_BORDER, f->space->border);
  set_color(C_PRIMARY, f->space->primary);
  set_color(C_ON_SURFACE, f->space->on_surface);
  set_color(C_ERROR, f->space->error);
  set_color(C_FRAME, f->ui->container);
  set_color(C_FRAME_SHADE, f->ui->surface_alt);
  set_color(C_GASKET, f->ui->border);
  set_color(C_BOLT, f->ui->primary);
  DrawTexturePro(
      white,
      (Rectangle){0, 0, 1, 1},
      (Rectangle){bb.x, bb.y, bb.width, bb.height},
      (Vector2){0, 0},
      0,
      WHITE
  );
  EndShaderMode();
}

// Unit vector on screen for a local minute of day, the same as dir_of in the shader: midnight
// points down, noon up.
static Vector2 dial_dir(float minutes) {
  float a = minutes / 1440.0f * 6.28318530718f + 1.57079632679f;
  return (Vector2){cosf(a), sinf(a)};
}

static void dial_frame_update(const Theme *t, const SkyDialInput *in) {
  time_t offset = (time_t)(in->utc_offset_hours * 3600.0);
  time_t local = in->now + offset;
  time_t day_start_utc = local - local % 86400 - offset;
  for (size_t k = 0; k < SAMPLES; k++) {
    frame.sun_alt[k] =
        (float)astro_sun_altitude(in->lat, in->lon, day_start_utc + (time_t)k * SAMPLE_STEP);
  }
  frame.now_min = (float)(local % 86400) / 60.0f;
  for (size_t i = 0; i < PRAYERS; i++) {
    frame.prayer_at[i] = (float)in->prayer_minutes[i];
  }
  frame.next = in->next;
  frame.space = t->space;
  frame.ui = &t->c;
}

void ui_sky_dial(
    const Theme *t, const char *id, float size, const SkyDialInput *in, const char *const labels[5],
    const char *const times[5], const char *const rules[5]
) {
  dial_frame_update(t, in);
  float k = t->text_scale;
  float label_w = LABEL_W * k, label_h = LABEL_H * k;
  float label_r = size / 2 + LABEL_OUT * k;
  uint16_t mx = (uint16_t)margin_x(t), my = (uint16_t)margin_y(t);
  // The porthole casts a soft shadow so it sits in the page instead of on it. The Draw element's
  // own .custom slot holds the paint callback, so the shadow goes on a wrapper of the same size.
  CC_CustomElementConfig shadow =
      Shadow(.offset = {0, 6}, .blur = 22, .color = theme_alpha(t->space->surface, 0.35f));
  Column(ui_id(id, "frame", -1), .layout = {.padding = {mx, mx, my, my}}) {
    Column(
        ui_id(id, "window", -1),
        .layout = {.sizing = {Fixed(size), Fixed(size)}},
        .cornerRadius = RadiusAll(size / 2),
        .custom = shadow
    ) {
      Draw(id, paint_dial, &frame, .layout = {.sizing = {Fixed(size), Fixed(size)}}) {
        for (int i = 0; i < PRAYERS; i++) {
          if (in->prayer_minutes[i] < 0) {
            continue;
          }
          bool next = i == in->next;
          float alpha = in->prayer_minutes[i] < frame.now_min && !next ? 0.6f : 1.0f;
          Vector2 d = dial_dir((float)in->prayer_minutes[i]);
          Column(
              ui_id(id, "label", i),
              .layout =
                  {.sizing = {Fixed(label_w), Fit()}, .childAlignment = {.x = AlignXCenter()}},
              .floating = {
                  .attachTo = CC_ATTACH_TO_PARENT,
                  .offset =
                      {size / 2 + d.x * label_r - label_w / 2, size / 2 + d.y * label_r - label_h},
                  .pointerCaptureMode = CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH
              }
          ) {
            ui_text(
                t,
                labels[i],
                (TextProps){.role = next ? TEXT_BODY_STRONG : TEXT_LABEL, .alpha = alpha}
            );
            ui_text(t, times[i], (TextProps){.role = TEXT_CAPTION, .alpha = alpha});
            ui_text(t, rules[i], (TextProps){.role = TEXT_MICRO, .alpha = 0.5f});
          }
        }
      }
    }
  }
}
