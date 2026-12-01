#include "organisms/sky_dial.h"
#include "astro/astro.h"
#include "atoms/atoms.h"
#include "organisms/sky_dial_shader.h"
#include "tokens/palette.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <math.h>
#include <raylib.h>
#include <rlgl.h>

enum { SAMPLES = 96, SAMPLE_STEP = 900, PRAYERS = 5 };
static const float RING_FRAC = 0.40f;
// Labels sit LABEL_OUT outside the dial's edge at every size, as they do at the design size of 470.
static const float LABEL_OUT = 44.0f, LABEL_W = 140.0f, LABEL_H = 32.0f;
// Compact labels hold only the name and time. Used when full labels leave the dial below
// COMPACT_BELOW.
static const float LABEL_W_COMPACT = 80.0f, COMPACT_BELOW = 300.0f;
// Sun altitudes, in degrees, where the day sky starts to fade in and where it is full day. The sky
// counts as dark for text below DARK_BELOW.
static const float DAY_FROM = -12.0f, DAY_FULL = 6.0f, DARK_BELOW = 0.45f;
// The light theme's sky never gets darker than this, so it stays a light theme at night.
static const float LIGHT_NIGHT_FLOOR = 0.8f;
// Where the galaxy sits, as fractions of the window, when no dial is on screen.
static const float GALAXY_X = 0.27f, GALAXY_Y = 0.6f, GALAXY_R = 0.3f;
// The galaxy spans a little beyond the time ring.
static const float GALAXY_OVER_RING = 1.15f;

static float label_w(bool compact) {
  return compact ? LABEL_W_COMPACT : LABEL_W;
}

// Space the labels need around the dial square, per side, at the theme's text scale.
static float margin_x(const Theme *t, bool compact) {
  return (LABEL_OUT + label_w(compact) / 2) * t->text_scale;
}

static float margin_y(const Theme *t) {
  return (LABEL_OUT + LABEL_H) * t->text_scale;
}

static float fit(const Theme *t, float w, float h, bool compact) {
  float by_w = w - 2 * margin_x(t, compact);
  float by_h = h - 2 * margin_y(t);
  return by_w < by_h ? by_w : by_h;
}

float sky_dial_fit(const Theme *t, float w, float h, bool *compact) {
  float full = fit(t, w, h, false);
  *compact = full < COMPACT_BELOW;
  return *compact ? fit(t, w, h, true) : full;
}

typedef enum {
  U_SIZE,
  U_MOUSE,
  U_TIME,
  U_NOW,
  U_DAY,
  U_SUN_ALT,
  U_PRAYER_AT,
  U_NEXT,
  U_RING,
  U_GALAXY,
  C_SPACE,
  C_BORDER,
  C_PRIMARY,
  C_ON_SURFACE,
  C_ERROR,
  C_DAY_TOP,
  C_DAY_BOTTOM,
  C_DAWN,
  C_DUSK,
  C_FAR,
  C_MID,
  C_NEAR,
  C_CLOUD,
  C_BIRD,
  U_BIRDS,
  U_BIRD_COUNT,
  U_COUNT
} Uniform;

static const char *const UNIFORM_NAMES[U_COUNT] = {
    "u_size",  "u_mouse",   "u_time",       "u_now",   "u_day",        "u_sun_alt", "u_prayer_at",
    "u_next",  "u_ring",    "u_galaxy",     "c_space", "c_border",     "c_primary", "c_on_surface",
    "c_error", "c_day_top", "c_day_bottom", "c_dawn",  "c_dusk",       "c_far",     "c_mid",
    "c_near",  "c_cloud",   "c_bird",       "u_birds", "u_bird_count",
};

typedef struct {
  float sun_alt[SAMPLES];
  float prayer_at[PRAYERS];
  float now_min;
  float day; // 0 night .. 1 day, always 0 in the dark theme
  int next;
  const char *dial_id; // interned id of the dial declared this frame, NULL when none
} SkyFrame;

static Shader shader;
static Texture2D white;
static int loc[U_COUNT];
static bool ready;
static SkyFrame frame;

bool sky_dial_init(void) {
  shader = LoadShaderFromMemory(NULL, SKY_DIAL_FS);
  // rlgl's own 1x1 white texture, so the quad carries real 0..1 texcoords.
  white = (Texture2D){
      .id = rlGetTextureIdDefault(),
      .width = 1,
      .height = 1,
      .mipmaps = 1,
      .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,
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

static float smoothstepf(float a, float b, float x) {
  float t = (x - a) / (b - a);
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  return t * t * (3 - 2 * t);
}

bool sky_begin_frame(const Theme *t, double lat, double lon, double utc_offset_hours, time_t now) {
  time_t offset = (time_t)(utc_offset_hours * 3600.0);
  time_t local = now + offset;
  time_t day_start_utc = local - local % 86400 - offset;
  for (size_t k = 0; k < SAMPLES; k++) {
    frame.sun_alt[k] = (float)astro_sun_altitude(lat, lon, day_start_utc + (time_t)k * SAMPLE_STEP);
  }
  frame.now_min = (float)(local % 86400) / 60.0f;
  float alt_now = (float)astro_sun_altitude(lat, lon, now);
  frame.day = t->dark ? 0.0f : fmaxf(LIGHT_NIGHT_FLOOR, smoothstepf(DAY_FROM, DAY_FULL, alt_now));
  frame.dial_id = NULL;
  return frame.day < DARK_BELOW;
}

static void set_color(Uniform u, CC_Color c) {
  float v[4] = {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f};
  SetShaderValue(shader, loc[u], v, SHADER_UNIFORM_VEC4);
}

static void set_float(Uniform u, float v) {
  SetShaderValue(shader, loc[u], &v, SHADER_UNIFORM_FLOAT);
}

// A small flock for the day sky. Each bird steers toward a slot around a target: the cursor while
// it has moved in the last FOLLOW_SECONDS, otherwise a point that drifts on its own, so the
// flock never stops. Birds keep apart, and bank with their vertical speed.
enum { BIRDS = 7 };
static const float FOLLOW_SECONDS = 2.5f, SPEED_FOLLOW = 220.0f, SPEED_WANDER = 80.0f;
static const float SPRING = 0.9f, DAMPING = 0.6f, SPACING = 26.0f, BIRD_MARGIN = 50.0f;

typedef struct {
  float x, y, vx, vy, phase;
} Bird;

static Bird birds[BIRDS];
static bool birds_ready;
static Vector2 last_mouse;
static double last_move;

// Birds keep below min_y, the top of the dial's frame, so they never cross the headline.
static void birds_step(CC_BoundingBox bb, Vector2 mouse, float min_y, float out[BIRDS][4]) {
  double now = GetTime();
  float dt = fminf(GetFrameTime(), 0.05f);
  if (!birds_ready) {
    for (int i = 0; i < BIRDS; i++) {
      birds[i] = (Bird){
          bb.width * (0.2f + 0.08f * (float)i),
          fmaxf(bb.height * 0.22f, min_y + BIRD_MARGIN) + 0.03f * bb.height * (float)(i % 3),
          40.0f,
          0.0f,
          0.9f * (float)i,
      };
    }
    last_mouse = mouse;
    birds_ready = true;
  }
  if (fabsf(mouse.x - last_mouse.x) + fabsf(mouse.y - last_mouse.y) > 1.0f) {
    last_move = now;
    last_mouse = mouse;
  }
  bool inside = mouse.x >= 0 && mouse.y >= 0 && mouse.x <= bb.width && mouse.y <= bb.height;
  bool follow = inside && now - last_move < FOLLOW_SECONDS;
  float tx = follow ? mouse.x : bb.width * (0.5f + 0.35f * sinf((float)now * 0.13f));
  float ty = follow ? mouse.y : bb.height * (0.3f + 0.12f * sinf((float)now * 0.21f));
  // Slots sit up to 41 px above the target (0.4 of the widest 102 px circle), inside BIRD_MARGIN.
  ty = fmaxf(ty, min_y + BIRD_MARGIN);
  float top = follow ? SPEED_FOLLOW : SPEED_WANDER;
  for (int i = 0; i < BIRDS; i++) {
    Bird *b = &birds[i];
    float a = 2.39996f * (float)i + (float)now * 0.2f;
    float r = 30.0f + 12.0f * (float)i;
    float ax = (tx + cosf(a) * r * 0.6f - b->x) * SPRING - b->vx * DAMPING;
    float ay = (ty + sinf(a) * r * 0.4f - b->y) * SPRING - b->vy * DAMPING;
    for (int j = 0; j < BIRDS; j++) {
      float dx = b->x - birds[j].x, dy = b->y - birds[j].y;
      float d2 = dx * dx + dy * dy;
      if (j != i && d2 < SPACING * SPACING && d2 > 0.01f) {
        ax += dx / d2 * 900.0f;
        ay += dy / d2 * 900.0f;
      }
    }
    b->vx += ax * dt;
    b->vy += ay * dt;
    float speed = sqrtf(b->vx * b->vx + b->vy * b->vy);
    if (speed > top) {
      b->vx *= top / speed;
      b->vy *= top / speed;
    }
    b->x += b->vx * dt;
    b->y += b->vy * dt;
    if (b->y < min_y) {
      b->y = min_y;
      b->vy = fmaxf(b->vy, 0.0f);
    }
    float tilt = fmaxf(-0.5f, fminf(0.5f, b->vy / 240.0f));
    out[i][0] = b->x;
    out[i][1] = b->y;
    out[i][2] = tilt;
    out[i][3] = b->phase;
  }
}

static void set_mix(int u, CC_Color a, CC_Color b, float t) {
  float v[4] = {
      (a.r + (b.r - a.r) * t) / 255.0f,
      (a.g + (b.g - a.g) * t) / 255.0f,
      (a.b + (b.b - a.b) * t) / 255.0f,
      1.0f
  };
  SetShaderValue(shader, loc[u], v, SHADER_UNIFORM_VEC4);
}

void sky_paint_backdrop(CC_BoundingBox bb, void *user) {
  const bool *show = user;
  if (!ready || (show != NULL && !*show)) {
    return;
  }
  float ring[4] = {0, 0, 0, 0};
  float galaxy[3] = {
      bb.width * GALAXY_X, bb.height * GALAXY_Y, fminf(bb.width, bb.height) * GALAXY_R
  };
  if (frame.dial_id != NULL) {
    CC_ElementData d = CC_ElementDataOf(frame.dial_id);
    if (d.found) {
      float size = fminf(d.boundingBox.width, d.boundingBox.height);
      ring[0] = d.boundingBox.x - bb.x + d.boundingBox.width / 2;
      ring[1] = d.boundingBox.y - bb.y + d.boundingBox.height / 2;
      ring[2] = RING_FRAC * size;
      ring[3] = 1;
      galaxy[0] = ring[0];
      galaxy[1] = ring[1];
      galaxy[2] = ring[2] * GALAXY_OVER_RING;
    }
  }
  Vector2 mouse = GetMousePosition();
  float dims[2] = {bb.width, bb.height};
  float pointer[2] = {mouse.x - bb.x, mouse.y - bb.y};
  BeginShaderMode(shader);
  SetShaderValue(shader, loc[U_SIZE], dims, SHADER_UNIFORM_VEC2);
  SetShaderValue(shader, loc[U_MOUSE], pointer, SHADER_UNIFORM_VEC2);
  set_float(U_TIME, (float)GetTime());
  set_float(U_NOW, frame.now_min);
  set_float(U_DAY, frame.day);
  SetShaderValueV(shader, loc[U_SUN_ALT], frame.sun_alt, SHADER_UNIFORM_FLOAT, SAMPLES);
  SetShaderValueV(shader, loc[U_PRAYER_AT], frame.prayer_at, SHADER_UNIFORM_FLOAT, PRAYERS);
  SetShaderValue(shader, loc[U_NEXT], &frame.next, SHADER_UNIFORM_INT);
  SetShaderValue(shader, loc[U_RING], ring, SHADER_UNIFORM_VEC4);
  SetShaderValue(shader, loc[U_GALAXY], galaxy, SHADER_UNIFORM_VEC3);
  set_color(C_SPACE, PALETTE_DARK.surface);
  set_color(C_BORDER, PALETTE_DARK.border);
  set_color(C_PRIMARY, PALETTE_DARK.primary);
  set_color(C_ON_SURFACE, PALETTE_DARK.on_surface);
  set_color(C_ERROR, PALETTE_DARK.error);
  set_color(C_DAY_TOP, PALETTE_LIGHT.surface_alt);
  set_color(C_DAY_BOTTOM, PALETTE_LIGHT.surface);
  set_color(C_DAWN, PALETTE_LIGHT.secondary);
  set_color(C_DUSK, PALETTE_LIGHT.secondary);
  set_mix(C_FAR, PALETTE_LIGHT.surface_alt, PALETTE_LIGHT.accent, 0.3f);
  set_mix(C_MID, PALETTE_LIGHT.surface_alt, PALETTE_LIGHT.on_accent, 0.25f);
  set_mix(C_NEAR, PALETTE_LIGHT.accent, PALETTE_LIGHT.on_accent, 0.55f);
  set_color(C_CLOUD, PALETTE_LIGHT.container);
  set_color(C_BIRD, PALETTE_LIGHT.on_surface);
  float flock[BIRDS][4] = {{0}};
  int bird_count = 0;
  if (frame.day > 0) {
    float min_y = bb.height * 0.25f;
    if (frame.dial_id != NULL) {
      CC_ElementData f = CC_ElementDataOf(ui_id(frame.dial_id, "frame", -1));
      min_y = f.found ? f.boundingBox.y - bb.y : min_y;
    }
    birds_step(bb, (Vector2){pointer[0], pointer[1]}, min_y, flock);
    bird_count = BIRDS;
  }
  SetShaderValueV(shader, loc[U_BIRDS], flock, SHADER_UNIFORM_VEC4, bird_count > 0 ? BIRDS : 1);
  SetShaderValue(shader, loc[U_BIRD_COUNT], &bird_count, SHADER_UNIFORM_INT);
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

// Labels of prayers close in time, such as Maghrib and Isha on a small dial, would overlap. Each
// overlapping pair moves apart, half each, along the axis that needs the shorter move.
static void separate_labels(const SkyDialInput *in, float w, const float h[PRAYERS], Vector2 at[]) {
  const float gap = (float)SPACE_1;
  for (int pass = 0; pass < 4; pass++) {
    for (int i = 0; i < PRAYERS; i++) {
      for (int j = 0; j < i; j++) {
        if (in->prayer_minutes[i] < 0 || in->prayer_minutes[j] < 0) {
          continue;
        }
        float dx = at[i].x - at[j].x, dy = at[i].y - at[j].y;
        float ox = w + gap - fabsf(dx);
        float oy = (dy >= 0 ? h[j] : h[i]) + gap - fabsf(dy);
        if (ox <= 0 || oy <= 0) {
          continue;
        }
        if (ox < oy) {
          float push = (dx >= 0 ? ox : -ox) / 2;
          at[i].x += push;
          at[j].x -= push;
        } else {
          float push = (dy >= 0 ? oy : -oy) / 2;
          at[i].y += push;
          at[j].y -= push;
        }
      }
    }
  }
}

int ui_sky_dial(
    const Theme *t, const char *id, float size, const SkyDialInput *in, const char *const labels[5],
    const char *const times[5], const char *const rules[5]
) {
  static bool hand_cursor = false;
  int clicked = -1;
  bool hovered = false;
  for (size_t i = 0; i < PRAYERS; i++) {
    frame.prayer_at[i] = (float)in->prayer_minutes[i];
  }
  frame.next = in->next;
  frame.dial_id = CC_StrIntern(id).chars;
  Theme sky = theme_on_sky(t);
  float k = t->text_scale;
  float lw = label_w(in->compact) * k, label_h = LABEL_H * k;
  float label_r = size / 2 + LABEL_OUT * k;
  uint16_t mx = (uint16_t)margin_x(t, in->compact), my = (uint16_t)margin_y(t);
  Vector2 at[PRAYERS];
  float h[PRAYERS];
  for (int i = 0; i < PRAYERS; i++) {
    Vector2 d = dial_dir((float)in->prayer_minutes[i]);
    at[i] = (Vector2){size / 2 + d.x * label_r - lw / 2, size / 2 + d.y * label_r - label_h};
    // Last frame's height. Three lines on the first frame.
    CC_ElementData last = CC_ElementDataOf(ui_id(id, "label", i));
    h[i] = last.found ? last.boundingBox.height : 2 * label_h;
  }
  separate_labels(in, lw, h, at);
  // The ring, the meteor and the galaxy behind them are painted by the window's sky backdrop,
  // centred on this box. The box only reserves the space and carries the labels.
  Column(ui_id(id, "frame", -1), .layout = {.padding = {mx, mx, my, my}}) {
    Column(id, .layout = {.sizing = {Fixed(size), Fixed(size)}}) {
      for (int i = 0; i < PRAYERS; i++) {
        if (in->prayer_minutes[i] < 0) {
          continue;
        }
        bool next = i == in->next;
        float alpha = in->prayer_minutes[i] < frame.now_min && !next ? 0.6f : 1.0f;
        const char *label_id = CC_StrIntern(ui_id(id, "label", i)).chars;
        if (CC_Clicked(label_id)) {
          clicked = i;
        }
        hovered = hovered || CC_Hovered(label_id);
        Column(
            label_id,
            .layout = {.sizing = {Fixed(lw), Fit()}, .childAlignment = {.x = AlignXCenter()}},
            .floating = {
                .attachTo = CC_ATTACH_TO_PARENT,
                .offset = {at[i].x, at[i].y},
                .pointerCaptureMode = CC_POINTER_CAPTURE_MODE_CAPTURE
            }
        ) {
          ui_text(
              &sky,
              labels[i],
              (TextProps){.role = next ? TEXT_BODY_STRONG : TEXT_LABEL, .alpha = alpha}
          );
          ui_text(&sky, times[i], (TextProps){.role = TEXT_CAPTION, .alpha = alpha});
          if (!in->compact) {
            ui_text(&sky, rules[i], (TextProps){.role = TEXT_MICRO, .alpha = 0.5f});
          }
        }
      }
    }
  }
  // A label is clickable, so it shows a pointing hand. Only undo the cursor this dial set.
  if (hovered != hand_cursor) {
    SetMouseCursor(hovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    hand_cursor = hovered;
  }
  return clicked;
}
