#include "organisms/sky_dial.h"
#include "astro/astro.h"
#include "atoms/atoms.h"
#include "organisms/sky_dial_shader.h"
#include <ccompose.h>
#include <math.h>
#include <raylib.h>
#include <rlgl.h>

enum { SAMPLES = 96, SAMPLE_STEP = 900, PRAYERS = 5 };
static const float RING_W = 18.0f, MOON_R = 15.0f;
static const float RING_FRAC = 0.40f;
// Labels sit LABEL_OUT outside the dial's edge at every size, as they do at the design size of 470.
static const float LABEL_OUT = 41.0f, LABEL_W = 120.0f, LABEL_H = 26.0f;

// Space the labels need around the dial square, per side.
static const float MARGIN_X = LABEL_OUT + LABEL_W / 2, MARGIN_Y = LABEL_OUT + LABEL_H;

float sky_dial_fit(float w, float h) {
  float by_w = w - 2 * MARGIN_X;
  float by_h = h - 2 * MARGIN_Y;
  return by_w < by_h ? by_w : by_h;
}

typedef enum {
  U_SIZE,
  U_TIME,
  U_NOW,
  U_MOON_AT,
  U_MOON_ILLUM,
  U_SUN_ALT,
  U_PRAYER_AT,
  U_NEXT,
  U_RING_R,
  U_RING_W,
  U_EARTH_R,
  U_MOON_ORBIT,
  U_MOON_R,
  C_SURFACE,
  C_SURFACE_ALT,
  C_BORDER,
  C_PRIMARY,
  C_ON_SURFACE,
  C_DISABLED,
  U_COUNT
} Uniform;

static const char *const UNIFORM_NAMES[U_COUNT] = {
    "u_size",    "u_time",       "u_now",        "u_moon_at",  "u_moon_illum",
    "u_sun_alt", "u_prayer_at",  "u_next",       "u_ring_r",   "u_ring_w",
    "u_earth_r", "u_moon_orbit", "u_moon_r",     "c_surface",  "c_surface_alt",
    "c_border",  "c_primary",    "c_on_surface", "c_disabled",
};

typedef struct {
  float sun_alt[SAMPLES];
  float prayer_at[PRAYERS];
  float now_min, moon_at, moon_illum;
  int next;
  const Palette *space;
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
  set_float(U_MOON_AT, f->moon_at);
  set_float(U_MOON_ILLUM, f->moon_illum);
  SetShaderValueV(shader, loc[U_SUN_ALT], f->sun_alt, SHADER_UNIFORM_FLOAT, SAMPLES);
  SetShaderValueV(shader, loc[U_PRAYER_AT], f->prayer_at, SHADER_UNIFORM_FLOAT, PRAYERS);
  SetShaderValue(shader, loc[U_NEXT], &f->next, SHADER_UNIFORM_INT);
  set_float(U_RING_R, RING_FRAC * size);
  set_float(U_RING_W, RING_W);
  set_float(U_EARTH_R, 0.13f * size);
  set_float(U_MOON_ORBIT, 0.25f * size);
  set_float(U_MOON_R, MOON_R);
  set_color(C_SURFACE, f->space->surface);
  set_color(C_SURFACE_ALT, f->space->surface_alt);
  set_color(C_BORDER, f->space->border);
  set_color(C_PRIMARY, f->space->primary);
  set_color(C_ON_SURFACE, f->space->on_surface);
  set_color(C_DISABLED, f->space->disabled);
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
  frame.moon_at =
      (float)fmod(frame.now_min + (360.0 - astro_moon_elongation(in->now)) / 15.0 * 60.0, 1440.0);
  frame.moon_illum = (float)astro_moon_illumination(in->now);
  for (size_t i = 0; i < PRAYERS; i++) {
    frame.prayer_at[i] = (float)in->prayer_minutes[i];
  }
  frame.next = in->next;
  frame.space = t->space;
}

void ui_sky_dial(
    const Theme *t, const char *id, float size, const SkyDialInput *in, const char *const labels[5],
    const char *const times[5], const char *const rules[5]
) {
  dial_frame_update(t, in);
  float label_r = size / 2 + LABEL_OUT;
  uint16_t mx = (uint16_t)MARGIN_X, my = (uint16_t)MARGIN_Y;
  Column(ui_id(id, "frame", -1), .layout = {.padding = {mx, mx, my, my}}) {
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
            .layout = {.sizing = {Fixed(LABEL_W), Fit()}, .childAlignment = {.x = AlignXCenter()}},
            .floating = {
                .attachTo = CC_ATTACH_TO_PARENT,
                .offset =
                    {size / 2 + d.x * label_r - LABEL_W / 2, size / 2 + d.y * label_r - LABEL_H},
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
