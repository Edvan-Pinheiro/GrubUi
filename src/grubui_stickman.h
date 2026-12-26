/* GrubUi-Boots — Procedural Native C Stick Man Engine (96 KiB RAM, 256x96, 60 FPS, Q16.16 Fixed-Point, ZERO float/SSE) */
#ifndef GRUBUI_STICKMAN_H
#define GRUBUI_STICKMAN_H

#include <grub/types.h>
#include <grub/misc.h>
#include <grub/bitmap.h>
#include <grub/time.h>

#define STICK_W 256
#define STICK_H 96
#define FX_SHIFT 16
#define FX_ONE (1 << FX_SHIFT)
#define FX(x) ((grub_int32_t)((x) * FX_ONE))

typedef grub_int32_t fx_t;

/* 65-entry quarter-wave sine LUT (0..256 brads = 0..90 deg, 1024 brads = 360 deg) in Q16.16 */
static const fx_t s_sin_q_lut[65] = {
      0,  1608,  3216,  4821,  6424,  8022,  9616, 11204,
  12785, 14359, 15924, 17479, 19024, 20557, 22078, 23586,
  25080, 26558, 28020, 29466, 30893, 32303, 33692, 35062,
  36410, 37736, 39040, 40320, 41576, 42806, 44011, 45190,
  46341, 47464, 48559, 49624, 50660, 51665, 52639, 53581,
  54491, 55368, 56212, 57022, 57798, 58538, 59244, 59914,
  60547, 61145, 61705, 62228, 62714, 63162, 63572, 63944,
  64277, 64571, 64827, 65043, 65220, 65358, 65457, 65516,
  65536
};

static inline fx_t
fx_mul (fx_t a, fx_t b)
{
  return (fx_t) (((grub_int64_t) a * (grub_int64_t) b) >> FX_SHIFT);
}

static inline fx_t
fx_sin (grub_int32_t brad)
{
  grub_int32_t b = brad & 1023;
  grub_int32_t q = b >> 8;
  grub_int32_t idx = b & 255;
  grub_int32_t i0, frac;
  fx_t v;
  if (q & 1)
    idx = 256 - idx;
  i0 = idx >> 2;
  frac = idx & 3;
  if (i0 >= 64)
    v = s_sin_q_lut[64];
  else
    v = s_sin_q_lut[i0] + (((s_sin_q_lut[i0 + 1] - s_sin_q_lut[i0]) * frac) >> 2);
  return (q >= 2) ? -v : v;
}

static inline fx_t
fx_cos (grub_int32_t brad)
{
  return fx_sin (brad + 256);
}

static inline grub_uint32_t
isqrt64 (grub_uint64_t n)
{
  grub_uint64_t res = 0;
  grub_uint64_t bit = (grub_uint64_t) 1 << 62;
  while (bit > n)
    bit >>= 2;
  while (bit != 0)
    {
      if (n >= res + bit)
        {
          n -= res + bit;
          res = (res >> 1) + bit;
        }
      else
        res >>= 1;
      bit >>= 2;
    }
  return (grub_uint32_t) res;
}

static inline fx_t
fx_lerp (fx_t a, fx_t b, fx_t t)
{
  return a + fx_mul (b - a, t);
}

static inline fx_t
fx_smoothstep (fx_t t)
{
  if (t <= 0)
    return 0;
  if (t >= FX_ONE)
    return FX_ONE;
  return fx_mul (fx_mul (t, t), 3 * FX_ONE - 2 * t);
}

static inline void
blend_px (grub_uint8_t *buf, int x, int y,
          grub_uint8_t r, grub_uint8_t g, grub_uint8_t b, grub_uint8_t a)
{
  grub_uint8_t *p;
  grub_uint32_t inv;
  if (a == 0 || x < 0 || x >= STICK_W || y < 0 || y >= STICK_H)
    return;
  p = buf + (y * STICK_W + x) * 4;
  if (a == 255)
    {
      p[0] = r; p[1] = g; p[2] = b; p[3] = 255;
      return;
    }
  inv = 255 - a;
  p[0] = (grub_uint8_t) ((r * a + p[0] * inv) / 255);
  p[1] = (grub_uint8_t) ((g * a + p[1] * inv) / 255);
  p[2] = (grub_uint8_t) ((b * a + p[2] * inv) / 255);
  p[3] = (grub_uint8_t) (a + (p[3] * inv) / 255);
}

static void
sdf_capsule (grub_uint8_t *buf, fx_t x1, fx_t y1, fx_t x2, fx_t y2, fx_t rad,
             grub_uint8_t r, grub_uint8_t g, grub_uint8_t b, grub_uint8_t alpha)
{
  int minx = ((x1 < x2 ? x1 : x2) - rad - FX_ONE) >> FX_SHIFT;
  int maxx = ((x1 > x2 ? x1 : x2) + rad + 2 * FX_ONE) >> FX_SHIFT;
  int miny = ((y1 < y2 ? y1 : y2) - rad - FX_ONE) >> FX_SHIFT;
  int maxy = ((y1 > y2 ? y1 : y2) + rad + 2 * FX_ONE) >> FX_SHIFT;
  grub_int64_t ax = x1 >> 8, ay = y1 >> 8;
  grub_int64_t bx = x2 >> 8, by = y2 >> 8;
  grub_int64_t abx = bx - ax, aby = by - ay;
  grub_int64_t ab2 = abx * abx + aby * aby;
  grub_int32_t rad8 = rad >> 8;
  int x, y;

  if (alpha == 0)
    return;
  if (minx < 0) minx = 0;
  if (miny < 0) miny = 0;
  if (maxx >= STICK_W) maxx = STICK_W - 1;
  if (maxy >= STICK_H) maxy = STICK_H - 1;

  for (y = miny; y <= maxy; y++)
    {
      grub_int64_t py = ((grub_int64_t) y << 8) + 128;
      for (x = minx; x <= maxx; x++)
        {
          grub_int64_t px = ((grub_int64_t) x << 8) + 128;
          grub_int64_t apx = px - ax, apy = py - ay;
          grub_int64_t qx, qy;
          grub_int32_t dist8, edge;
          if (ab2 <= 0)
            {
              qx = apx;
              qy = apy;
            }
          else
            {
              grub_int64_t t256 = ((apx * abx + apy * aby) << 8) / ab2;
              if (t256 < 0) t256 = 0;
              if (t256 > 256) t256 = 256;
              qx = apx - ((abx * t256) >> 8);
              qy = apy - ((aby * t256) >> 8);
            }
          dist8 = (grub_int32_t) isqrt64 ((grub_uint64_t) (qx * qx + qy * qy));
          edge = rad8 + 192 - dist8;
          if (edge > 0)
            {
              grub_uint32_t cov = (edge >= 384) ? 255 : (grub_uint32_t) ((edge * 255) / 384);
              blend_px (buf, x, y, r, g, b, (grub_uint8_t) ((cov * alpha) / 255));
            }
        }
    }
}

static void
sdf_circle (grub_uint8_t *buf, fx_t cx, fx_t cy, fx_t rad,
            grub_uint8_t r, grub_uint8_t g, grub_uint8_t b, grub_uint8_t alpha)
{
  sdf_capsule (buf, cx, cy, cx, cy, rad, r, g, b, alpha);
}

static void
sdf_shadow (grub_uint8_t *buf, fx_t cx, fx_t cy, fx_t rx, fx_t ry, grub_uint8_t alpha)
{
  int minx = (cx - rx - FX_ONE) >> FX_SHIFT;
  int maxx = (cx + rx + FX_ONE) >> FX_SHIFT;
  int miny = (cy - ry - FX_ONE) >> FX_SHIFT;
  int maxy = (cy + ry + FX_ONE) >> FX_SHIFT;
  grub_int64_t cx8 = cx >> 8, cy8 = cy >> 8;
  grub_int64_t rx8 = (rx >> 8) > 0 ? (rx >> 8) : 1;
  grub_int64_t ry8 = (ry >> 8) > 0 ? (ry >> 8) : 1;
  int x, y;
  if (minx < 0) minx = 0;
  if (miny < 0) miny = 0;
  if (maxx >= STICK_W) maxx = STICK_W - 1;
  if (maxy >= STICK_H) maxy = STICK_H - 1;
  for (y = miny; y <= maxy; y++)
    {
      grub_int64_t dy = (((grub_int64_t) y << 8) + 128 - cy8);
      grub_int64_t ny = (dy << 8) / ry8;
      for (x = minx; x <= maxx; x++)
        {
          grub_int64_t dx = (((grub_int64_t) x << 8) + 128 - cx8);
          grub_int64_t nx = (dx << 8) / rx8;
          grub_int64_t d2 = nx * nx + ny * ny;
          if (d2 < 65536)
            {
              grub_uint32_t fall = (grub_uint32_t) (65536 - d2);
              grub_uint8_t a = (grub_uint8_t) ((fall * alpha) >> 16);
              blend_px (buf, x, y, 4, 10, 24, a);
            }
        }
    }
}

struct stick_pose
{
  fx_t pos_x, pelvis_y;
  fx_t spine_tilt, head_tilt;
  fx_t sh_l, el_l, sh_r, el_r;
  fx_t hip_l, kn_l, hip_r, kn_r;
  fx_t squash, jump_y, arc;
  fx_t dir; /* +FX_ONE facing right, -FX_ONE facing left */
  /* Lightsaber & energy effects */
  fx_t saber_len;   /* 0..FX(28) */
  fx_t saber_ang;   /* brads in Q16.16: 0=up, 256=forward */
  fx_t trail_ang;   /* previous blade angle for slash trail */
  fx_t trail_alpha; /* 0..FX_ONE */
  fx_t charge_amt;  /* 0..FX_ONE energy sphere charge */
  fx_t blast_amt;   /* 0..FX_ONE energy beam progress */
  fx_t spark_amt;   /* 0..FX_ONE sparks intensity */
};

static const struct stick_pose POSE_IDLE = {
  FX (54.0), 0, (7 << 16), (3 << 16),
  -(36 << 16), (57 << 16), (39 << 16), (52 << 16),
  -(26 << 16), (13 << 16), (26 << 16), (13 << 16),
  FX_ONE, 0, 0, FX_ONE,
  0, (128 << 16), (128 << 16), 0, 0, 0, 0
};

static const struct stick_pose POSE_SABER_READY = {
  FX (172.0), (2 << 16), (16 << 16), -(8 << 16),
  -(50 << 16), (65 << 16), (110 << 16), (25 << 16),
  -(55 << 16), (35 << 16), (62 << 16), (28 << 16),
  FX (1.03), 0, 0, FX_ONE,
  FX (28.0), (48 << 16), (48 << 16), 0, 0, 0, 0
};

static const struct stick_pose POSE_SABER_HIGH = {
  FX (172.0), (1 << 16), -(18 << 16), (10 << 16),
  -(65 << 16), (70 << 16), (210 << 16), (20 << 16),
  -(48 << 16), (30 << 16), (55 << 16), (24 << 16),
  FX_ONE, 0, 0, FX_ONE,
  FX (29.0), -(40 << 16), -(40 << 16), 0, 0, 0, 0
};

static const struct stick_pose POSE_SABER_SLASH1 = {
  FX (176.0), (4 << 16), (36 << 16), -(20 << 16),
  -(85 << 16), (80 << 16), (65 << 16), (12 << 16),
  -(75 << 16), (55 << 16), (82 << 16), (38 << 16),
  FX (1.05), 0, 0, FX_ONE,
  FX (30.0), (310 << 16), -(30 << 16), FX_ONE, 0, 0, FX_ONE
};

static const struct stick_pose POSE_SABER_SLASH2 = {
  FX (180.0), (3 << 16), (24 << 16), -(14 << 16),
  -(40 << 16), (55 << 16), (145 << 16), (10 << 16),
  -(65 << 16), (45 << 16), (72 << 16), (32 << 16),
  FX (1.04), 0, 0, FX_ONE,
  FX (30.0), (110 << 16), (310 << 16), FX_ONE, 0, 0, FX_ONE
};

static const struct stick_pose POSE_CROUCH = {
  FX (172.0), (8 << 16), (58 << 16), -(36 << 16),
  -(122 << 16), (105 << 16), -(90 << 16), (117 << 16),
  (117 << 16), (204 << 16), (68 << 16), (171 << 16),
  FX (1.13), 0, 0, FX_ONE,
  0, 0, 0, 0, 0, 0, 0
};

static const struct stick_pose POSE_KICK = {
  FX (174.0), -(3 << 16), -(46 << 16), (24 << 16),
  -(179 << 16), (90 << 16), (236 << 16), (48 << 16),
  -(106 << 16), (204 << 16), (225 << 16), (20 << 16),
  FX (0.95), (22 << 16), FX_ONE, FX_ONE,
  0, 0, 0, 0, 0, 0, FX (0.5)
};

static const struct stick_pose POSE_CHARGE = {
  FX (172.0), (6 << 16), (32 << 16), -(18 << 16),
  (82 << 16), (112 << 16), (98 << 16), (104 << 16),
  -(85 << 16), (95 << 16), (82 << 16), (85 << 16),
  FX (1.10), 0, 0, FX_ONE,
  0, 0, 0, 0, FX_ONE, 0, 0
};

static const struct stick_pose POSE_BLAST = {
  FX (170.0), (4 << 16), (26 << 16), -(14 << 16),
  (124 << 16), (10 << 16), (132 << 16), (8 << 16),
  -(80 << 16), (72 << 16), (78 << 16), (54 << 16),
  FX (1.06), 0, 0, FX_ONE,
  0, 0, 0, 0, FX (0.4), FX_ONE, FX_ONE
};

static void
pose_lerp (struct stick_pose *out, const struct stick_pose *a,
           const struct stick_pose *b, fx_t t)
{
  out->pos_x = fx_lerp (a->pos_x, b->pos_x, t);
  out->pelvis_y = fx_lerp (a->pelvis_y, b->pelvis_y, t);
  out->spine_tilt = fx_lerp (a->spine_tilt, b->spine_tilt, t);
  out->head_tilt = fx_lerp (a->head_tilt, b->head_tilt, t);
  out->sh_l = fx_lerp (a->sh_l, b->sh_l, t);
  out->el_l = fx_lerp (a->el_l, b->el_l, t);
  out->sh_r = fx_lerp (a->sh_r, b->sh_r, t);
  out->el_r = fx_lerp (a->el_r, b->el_r, t);
  out->hip_l = fx_lerp (a->hip_l, b->hip_l, t);
  out->kn_l = fx_lerp (a->kn_l, b->kn_l, t);
  out->hip_r = fx_lerp (a->hip_r, b->hip_r, t);
  out->kn_r = fx_lerp (a->kn_r, b->kn_r, t);
  out->squash = fx_lerp (a->squash, b->squash, t);
  out->jump_y = fx_lerp (a->jump_y, b->jump_y, t);
  out->arc = fx_lerp (a->arc, b->arc, t);
  out->dir = fx_lerp (a->dir, b->dir, t);
  out->saber_len = fx_lerp (a->saber_len, b->saber_len, t);
  out->saber_ang = fx_lerp (a->saber_ang, b->saber_ang, t);
  out->trail_ang = fx_lerp (a->trail_ang, b->trail_ang, t);
  out->trail_alpha = fx_lerp (a->trail_alpha, b->trail_alpha, t);
  out->charge_amt = fx_lerp (a->charge_amt, b->charge_amt, t);
  out->blast_amt = fx_lerp (a->blast_amt, b->blast_amt, t);
  out->spark_amt = fx_lerp (a->spark_amt, b->spark_amt, t);
}

static void
eval_walk (fx_t pos_x, fx_t dir, grub_int32_t walk_brad, fx_t blend, struct stick_pose *p)
{
  fx_t s = fx_sin (walk_brad);
  fx_t c = fx_cos (walk_brad);
  fx_t s2 = fx_sin (walk_brad * 2);
  *p = POSE_IDLE;
  p->pos_x = pos_x;
  p->dir = dir;
  p->spine_tilt = fx_mul ((20 << 16), blend);
  p->head_tilt = fx_mul (-(10 << 16), blend);
  p->pelvis_y = fx_mul (FX (1.4), fx_mul (FX_ONE - s2, blend));
  p->hip_l = fx_mul (s, fx_mul ((115 << 16), blend));
  p->hip_r = -p->hip_l;
  p->kn_l = fx_mul ((70 << 16) + fx_mul (-c, (55 << 16)), blend);
  p->kn_r = fx_mul ((70 << 16) + fx_mul (c, (55 << 16)), blend);
  if (p->kn_l < 0) p->kn_l = 0;
  if (p->kn_r < 0) p->kn_r = 0;
  p->sh_l = fx_mul (-s, fx_mul ((95 << 16), blend));
  p->sh_r = fx_mul (s, fx_mul ((95 << 16), blend));
  p->el_l = (55 << 16);
  p->el_r = (55 << 16);
}

/* 12.0-second (12000 ms) seamless loop @ 60 FPS:
   0.0-1.8s: Idle @ x=54
   1.8-3.6s: Walk forward x=54 -> 172 (dir=+1)
   3.6-5.6s: Blue Lightsaber ignition + 2-hit slash combo with cyan trail & sparks
   5.6-7.8s: Flying martial kick + Energy Charge sphere + Blue Power Beam blast
   7.8-8.8s: Heroic recovery settle @ x=172
   8.8-10.8s: Walk back x=172 -> 54 (dir=-1)
   10.8-12.0s: Turn front & settle into Idle @ x=54 */
static void
eval_pose (grub_uint32_t t_ms, struct stick_pose *p)
{
  grub_uint32_t t = t_ms % 12000;
  struct stick_pose idle_r = POSE_IDLE;
  idle_r.pos_x = FX (172.0);

  if (t < 1800)
    {
      grub_int32_t ph = (grub_int32_t) ((t * 1024) / 1800);
      fx_t s = fx_sin (ph);
      fx_t c = fx_cos (ph);
      *p = POSE_IDLE;
      p->pelvis_y += fx_mul (s, FX (1.0));
      p->spine_tilt += fx_mul (s, (4 << 16));
      p->head_tilt += fx_mul (c, (5 << 16));
      p->sh_l += fx_mul (s, (8 << 16));
      p->sh_r -= fx_mul (s, (8 << 16));
      return;
    }
  if (t < 3600)
    {
      grub_uint32_t wt = t - 1800;
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) wt << 16) / 1800));
      fx_t pos_x = fx_lerp (FX (54.0), FX (172.0), u);
      fx_t ramp = FX_ONE;
      if (wt < 260) ramp = fx_smoothstep ((fx_t) (((grub_int64_t) wt << 16) / 260));
      else if (wt > 1540) ramp = fx_smoothstep ((fx_t) (((grub_int64_t) (1800 - wt) << 16) / 260));
      grub_int32_t walk_brad = (grub_int32_t) ((wt * 5 * 512) / 1800);
      eval_walk (pos_x, FX_ONE, walk_brad, ramp, p);
      return;
    }
  /* 3600..4050: Draw & ignite lightsaber */
  if (t < 4050)
    {
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 3600) << 16) / 450));
      pose_lerp (p, &idle_r, &POSE_SABER_READY, u);
      return;
    }
  /* 4050..4300: Raise saber high */
  if (t < 4300)
    {
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 4050) << 16) / 250));
      pose_lerp (p, &POSE_SABER_READY, &POSE_SABER_HIGH, u);
      return;
    }
  /* 4300..4700: Slash 1 (diagonal downward + cyan trail & sparks) */
  if (t < 4700)
    {
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 4300) << 16) / 400));
      pose_lerp (p, &POSE_SABER_HIGH, &POSE_SABER_SLASH1, u);
      p->trail_ang = POSE_SABER_HIGH.saber_ang;
      p->trail_alpha = (u < FX (0.6)) ? FX_ONE : fx_lerp (FX_ONE, 0, (u - FX (0.6)) * 2);
      return;
    }
  /* 4700..5200: Slash 2 (wide spinning upward-forward slash) */
  if (t < 5200)
    {
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 4700) << 16) / 500));
      pose_lerp (p, &POSE_SABER_SLASH1, &POSE_SABER_SLASH2, u);
      p->trail_ang = POSE_SABER_SLASH1.saber_ang;
      p->trail_alpha = (u < FX (0.65)) ? FX_ONE : fx_lerp (FX_ONE, 0, (u - FX (0.65)) * 2);
      return;
    }
  /* 5200..5600: Retract lightsaber into crouch anticipation */
  if (t < 5600)
    {
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 5200) << 16) / 400));
      pose_lerp (p, &POSE_SABER_SLASH2, &POSE_CROUCH, u);
      return;
    }
  /* 5600..6050: Agile flying martial kick */
  if (t < 6050)
    {
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 5600) << 16) / 450));
      grub_int32_t arc_b = (grub_int32_t) ((fx_mul (u, (256 << 16))) >> 16);
      pose_lerp (p, &POSE_CROUCH, &POSE_KICK, u);
      p->jump_y = fx_mul (POSE_KICK.jump_y, fx_sin (arc_b));
      return;
    }
  /* 6050..6450: Land directly into low fighting charge stance */
  if (t < 6450)
    {
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 6050) << 16) / 400));
      grub_int32_t arc_b = (grub_int32_t) ((fx_mul (u, (256 << 16))) >> 16);
      pose_lerp (p, &POSE_KICK, &POSE_CHARGE, u);
      p->jump_y = fx_mul (POSE_KICK.jump_y, fx_cos (arc_b));
      return;
    }
  /* 6450..7050: Charge pulsing cyan/white energy sphere between hands */
  if (t < 7050)
    {
      grub_uint32_t ct = t - 6450;
      fx_t pulse = fx_sin ((grub_int32_t) ((ct * 2048) / 600));
      *p = POSE_CHARGE;
      p->charge_amt = FX (0.75) + fx_mul (pulse, FX (0.25));
      p->pelvis_y += fx_mul (pulse, FX (0.8));
      return;
    }
  /* 7050..7800: Fire Blue Power Beam forward to x~248 */
  if (t < 7800)
    {
      grub_uint32_t bt = t - 7050;
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) bt << 16) / 300));
      if (bt < 300)
        pose_lerp (p, &POSE_CHARGE, &POSE_BLAST, u);
      else
        {
          *p = POSE_BLAST;
          if (bt > 550)
            {
              fx_t fade = fx_smoothstep ((fx_t) (((grub_int64_t) (7800 - t) << 16) / 200));
              p->blast_amt = fade;
              p->spark_amt = fade;
            }
        }
      return;
    }
  /* 7800..8800: Heroic recovery settle */
  if (t < 8800)
    {
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 7800) << 16) / 1000));
      pose_lerp (p, &POSE_BLAST, &idle_r, u);
      p->blast_amt = 0;
      p->charge_amt = 0;
      return;
    }
  /* 8800..10800: Walk back left x=172 -> 54 */
  if (t < 10800)
    {
      grub_uint32_t wt = t - 8800;
      fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) wt << 16) / 2000));
      fx_t pos_x = fx_lerp (FX (172.0), FX (54.0), u);
      fx_t ramp = FX_ONE;
      if (wt < 280) ramp = fx_smoothstep ((fx_t) (((grub_int64_t) wt << 16) / 280));
      else if (wt > 1720) ramp = fx_smoothstep ((fx_t) (((grub_int64_t) (2000 - wt) << 16) / 280));
      grub_int32_t walk_brad = (grub_int32_t) ((wt * 5 * 512) / 2000);
      eval_walk (pos_x, -FX_ONE, walk_brad, ramp, p);
      return;
    }
  /* 10800..12000: Turn front & settle into Idle @ x=54 */
  {
    fx_t u = fx_smoothstep ((fx_t) (((grub_int64_t) (t - 10800) << 16) / 1200));
    struct stick_pose idle_l = POSE_IDLE;
    idle_l.dir = -FX_ONE;
    pose_lerp (p, &idle_l, &POSE_IDLE, u);
  }
}

/* Persistent 96 KiB static bitmap & Verlet scarf state */
static struct grub_video_bitmap *s_stick_bmp = 0;
static fx_t s_scarf_ax[6], s_scarf_ay[6];
static fx_t s_scarf_bx[6], s_scarf_by[6];
static int s_scarf_init = 0;
static grub_uint64_t s_last_scarf_ms = 0;
static fx_t s_last_x = FX (54.0);

static void
fk_limb (fx_t ox, fx_t oy, fx_t a1, fx_t l1, fx_t a2, fx_t l2, fx_t dir,
         fx_t *mx, fx_t *my, fx_t *ex, fx_t *ey)
{
  grub_int32_t b1 = fx_mul (a1, dir) >> FX_SHIFT;
  grub_int32_t b2 = fx_mul (a1 + a2, dir) >> FX_SHIFT;
  *mx = ox + fx_mul (fx_sin (b1), l1);
  *my = oy + fx_mul (fx_cos (b1), l1);
  *ex = *mx + fx_mul (fx_sin (b2), l2);
  *ey = *my + fx_mul (fx_cos (b2), l2);
}

static void
draw_sparks (grub_uint8_t *buf, fx_t ox, fx_t oy, grub_uint32_t t_ms, fx_t amt)
{
  int k;
  grub_uint8_t a;
  grubui_rgb_t sp = g_grubui_cfg.stick_spark_color;
  grubui_rgb_t co = g_grubui_cfg.stick_saber_core_color;
  if (amt <= FX (0.05))
    return;
  a = (grub_uint8_t) ((230 * amt) >> FX_SHIFT);
  for (k = 0; k < 5; k++)
    {
      grub_int32_t b = (grub_int32_t) (((t_ms * 3 + k * 210) % 1024));
      fx_t dist = FX (4.0) + ((grub_int32_t) ((t_ms / 15 + k * 7) % 14) << 16);
      fx_t sx = ox + fx_mul (fx_cos (b), dist);
      fx_t sy = oy + fx_mul (fx_sin (b), fx_mul (dist, FX (0.6)));
      sdf_circle (buf, sx, sy, FX (1.1), sp.r, sp.g, sp.b, a);
      sdf_circle (buf, sx, sy, FX (0.5), co.r, co.g, co.b, a);
    }
}

static struct grub_video_bitmap *
grubui_stickman_render (grub_uint64_t now_ms)
{
  struct stick_pose p;
  grub_uint8_t *buf;
  fx_t ground_y = FX (86.0);
  fx_t hip_x, hip_y, neck_x, neck_y, head_x, head_y, sh_x, sh_y;
  fx_t torso_len, head_r = FX (7.2);
  fx_t elb_lx, elb_ly, hand_lx, hand_ly, elb_rx, elb_ry, hand_rx, hand_ry;
  fx_t knee_lx, knee_ly, foot_lx, foot_ly, knee_rx, knee_ry, foot_rx, foot_ry;
  fx_t wind_x, wind_y, vx;
  grub_uint64_t eff_ms;
  grubui_rgb_t c_body, c_back, c_head, c_scarf, c_scarf_b, c_sc_core, c_sc_glow, c_beam, c_spark;
  int i;

  if (! g_grubui_cfg.loaded)
    grubui_config_set_defaults (&g_grubui_cfg);
  if (! g_grubui_cfg.stick_enabled)
    return 0;

  c_body = g_grubui_cfg.stick_body_color;
  c_back = grubui_rgb ((grub_uint8_t) ((c_body.r * 62) / 100),
                       (grub_uint8_t) ((c_body.g * 62) / 100),
                       (grub_uint8_t) ((c_body.b * 62) / 100));
  c_head = g_grubui_cfg.stick_head_color;
  c_scarf = g_grubui_cfg.stick_scarf_color;
  c_scarf_b = grubui_rgb ((grub_uint8_t) ((c_scarf.r * 80) / 100),
                          (grub_uint8_t) ((c_scarf.g * 80) / 100),
                          (grub_uint8_t) ((c_scarf.b * 80) / 100));
  c_sc_core = g_grubui_cfg.stick_saber_core_color;
  c_sc_glow = g_grubui_cfg.stick_saber_glow_color;
  c_beam = g_grubui_cfg.stick_beam_color;
  c_spark = g_grubui_cfg.stick_spark_color;

  eff_ms = (now_ms * (grub_uint64_t) g_grubui_cfg.stick_speed_percent) / 100;

  if (! s_stick_bmp)
    {
      if (grub_video_bitmap_create (&s_stick_bmp, STICK_W, STICK_H,
                                    GRUB_VIDEO_BLIT_FORMAT_RGBA_8888) != GRUB_ERR_NONE)
        {
          grub_errno = GRUB_ERR_NONE;
          return 0;
        }
    }

  buf = (grub_uint8_t *) s_stick_bmp->data;
  grub_memset (buf, 0, STICK_W * STICK_H * 4);

  eval_pose ((grub_uint32_t) (eff_ms % 12000), &p);

  torso_len = (fx_t) (((grub_int64_t) FX (22.0) << FX_SHIFT) / p.squash);
  hip_x = p.pos_x;
  hip_y = ground_y - FX (25.5) + p.pelvis_y - p.jump_y;

  {
    grub_int32_t sb = fx_mul (p.spine_tilt, p.dir) >> FX_SHIFT;
    grub_int32_t hb = fx_mul (p.spine_tilt + p.head_tilt, p.dir) >> FX_SHIFT;
    neck_x = hip_x + fx_mul (fx_sin (sb), torso_len);
    neck_y = hip_y - fx_mul (fx_cos (sb), torso_len);
    head_x = neck_x + fx_mul (fx_sin (hb), head_r + FX (1.5));
    head_y = neck_y - fx_mul (fx_cos (hb), head_r + FX (1.5));
  }

  sh_x = fx_lerp (hip_x, neck_x, FX (0.88));
  sh_y = fx_lerp (hip_y, neck_y, FX (0.88));

  fk_limb (sh_x, sh_y, p.sh_l, FX (12.0), -p.el_l, FX (11.0), p.dir,
           &elb_lx, &elb_ly, &hand_lx, &hand_ly);
  fk_limb (sh_x, sh_y, p.sh_r, FX (12.0), -p.el_r, FX (11.0), p.dir,
           &elb_rx, &elb_ry, &hand_rx, &hand_ry);
  fk_limb (hip_x, hip_y, p.hip_l, FX (14.0), -p.kn_l, FX (14.0), p.dir,
           &knee_lx, &knee_ly, &foot_lx, &foot_ly);
  fk_limb (hip_x, hip_y, p.hip_r, FX (14.0), -p.kn_r, FX (14.0), p.dir,
           &knee_rx, &knee_ry, &foot_rx, &foot_ry);

  if (p.jump_y < FX (1.0))
    {
      fx_t mf = (foot_ly > foot_ry) ? foot_ly : foot_ry;
      if (mf > ground_y)
        {
          fx_t dy = mf - ground_y;
          hip_y -= dy; neck_y -= dy; head_y -= dy; sh_y -= dy;
          elb_ly -= dy; hand_ly -= dy; elb_ry -= dy; hand_ry -= dy;
          knee_ly -= dy; foot_ly -= dy; knee_ry -= dy; foot_ry -= dy;
        }
    }

  if (! s_scarf_init)
    {
      for (i = 0; i < 6; i++)
        {
          s_scarf_ax[i] = neck_x - i * FX (4.2);
          s_scarf_ay[i] = neck_y + i * FX (1.0);
          s_scarf_bx[i] = neck_x - i * FX (3.6);
          s_scarf_by[i] = neck_y + i * FX (1.4);
        }
      s_scarf_init = 1;
      s_last_scarf_ms = now_ms;
      s_last_x = hip_x;
    }

  if (now_ms != s_last_scarf_ms)
    {
      grub_int32_t wb = (grub_int32_t) ((now_ms * 1024) / 2200);
      fx_t back_dir = (p.dir >= 0) ? -FX_ONE : FX_ONE;
      vx = hip_x - s_last_x;
      s_last_x = hip_x;
      wind_x = fx_mul (back_dir, FX (1.8) + (p.jump_y >> 4) + (p.blast_amt >> 1))
               - vx + fx_mul (fx_sin (wb), FX (0.6));
      wind_y = FX (0.8) + fx_mul (fx_cos (wb), FX (0.4));
      s_scarf_ax[0] = neck_x + fx_mul (back_dir, FX (1.5));
      s_scarf_ay[0] = neck_y + FX (1.0);
      s_scarf_bx[0] = neck_x + fx_mul (back_dir, FX (1.5));
      s_scarf_by[0] = neck_y + FX (1.2);
      for (i = 1; i < 6; i++)
        {
          fx_t nx = s_scarf_ax[i] + wind_x;
          fx_t ny = s_scarf_ay[i] + wind_y;
          fx_t dx, dy;
          grub_uint32_t d;
          if (ny > neck_y - FX (2.0) && ny < hip_y + FX (10.0))
            {
              if (back_dir < 0 && nx > hip_x - FX (5.0)) nx = hip_x - FX (6.0);
              if (back_dir > 0 && nx < hip_x + FX (5.0)) nx = hip_x + FX (6.0);
            }
          dx = nx - s_scarf_ax[i - 1];
          dy = ny - s_scarf_ay[i - 1];
          d = isqrt64 ((grub_uint64_t) (((grub_int64_t) (dx >> 8) * (dx >> 8))
                                        + ((grub_int64_t) (dy >> 8) * (dy >> 8))));
          if (d < 1) d = 1;
          s_scarf_ax[i] = s_scarf_ax[i - 1] + (fx_t) (((grub_int64_t) (dx >> 8) * 1080) / (grub_int64_t) d << 8);
          s_scarf_ay[i] = s_scarf_ay[i - 1] + (fx_t) (((grub_int64_t) (dy >> 8) * 1080) / (grub_int64_t) d << 8);

          nx = s_scarf_bx[i] + fx_mul (wind_x, FX (0.8));
          ny = s_scarf_by[i] + wind_y + FX (0.2);
          if (ny > neck_y - FX (2.0) && ny < hip_y + FX (10.0))
            {
              if (back_dir < 0 && nx > hip_x - FX (5.0)) nx = hip_x - FX (6.0);
              if (back_dir > 0 && nx < hip_x + FX (5.0)) nx = hip_x + FX (6.0);
            }
          dx = nx - s_scarf_bx[i - 1];
          dy = ny - s_scarf_by[i - 1];
          d = isqrt64 ((grub_uint64_t) (((grub_int64_t) (dx >> 8) * (dx >> 8))
                                        + ((grub_int64_t) (dy >> 8) * (dy >> 8))));
          if (d < 1) d = 1;
          s_scarf_bx[i] = s_scarf_bx[i - 1] + (fx_t) (((grub_int64_t) (dx >> 8) * 950) / (grub_int64_t) d << 8);
          s_scarf_by[i] = s_scarf_by[i - 1] + (fx_t) (((grub_int64_t) (dy >> 8) * 950) / (grub_int64_t) d << 8);
        }
      s_last_scarf_ms = now_ms;
    }

  /* 1. Ground shadow */
  {
    fx_t sc = FX_ONE - (p.jump_y / 40);
    if (sc < FX (0.45)) sc = FX (0.45);
    sdf_shadow (buf, hip_x, ground_y + FX (1.5), fx_mul (FX (16.0), sc),
                fx_mul (FX (3.0), sc), (grub_uint8_t) ((160 * sc) >> FX_SHIFT));
  }

  /* 2. BACK LAYER: Dual-tail scarf */
  for (i = 0; i < 5; i++)
    {
      fx_t rad_b = fx_lerp (FX (2.4), FX (1.1), (i << 16) / 5);
      sdf_capsule (buf, s_scarf_bx[i], s_scarf_by[i], s_scarf_bx[i + 1], s_scarf_by[i + 1],
                   rad_b, c_scarf_b.r, c_scarf_b.g, c_scarf_b.b, 240);
    }
  for (i = 0; i < 5; i++)
    {
      fx_t rad_a = fx_lerp (FX (3.0), FX (1.3), (i << 16) / 5);
      sdf_capsule (buf, s_scarf_ax[i], s_scarf_ay[i], s_scarf_ax[i + 1], s_scarf_ay[i + 1],
                   rad_a, c_scarf.r, c_scarf.g, c_scarf.b, 255);
      sdf_capsule (buf, s_scarf_ax[i], s_scarf_ay[i] - FX (0.6),
                   s_scarf_ax[i + 1], s_scarf_ay[i + 1] - FX (0.6),
                   FX (0.6), c_spark.r, c_spark.g, c_spark.b, 170);
    }

  /* 3. Energy arc during agile jump kick */
  if (p.arc > FX (0.05))
    {
      grub_uint8_t aa = (grub_uint8_t) ((195 * p.arc) >> FX_SHIFT);
      fx_t r_arc = FX (21.0);
      int seg;
      for (seg = -2; seg < 3; seg++)
        {
          grub_int32_t b0 = seg * 40;
          grub_int32_t b1 = (seg + 1) * 40;
          fx_t x0 = hip_x + fx_mul (fx_cos (b0), r_arc);
          fx_t y0 = hip_y - FX (3.0) + fx_mul (fx_sin (b0), r_arc);
          fx_t x1 = hip_x + fx_mul (fx_cos (b1), r_arc);
          fx_t y1 = hip_y - FX (3.0) + fx_mul (fx_sin (b1), r_arc);
          sdf_capsule (buf, x0, y0, x1, y1, FX (1.3), c_sc_glow.r, c_sc_glow.g, c_sc_glow.b, aa);
        }
    }

  /* 4. Back limbs */
  sdf_capsule (buf, sh_x, sh_y, elb_lx, elb_ly, FX (1.8), c_back.r, c_back.g, c_back.b, 255);
  sdf_capsule (buf, elb_lx, elb_ly, hand_lx, hand_ly, FX (1.6), c_back.r, c_back.g, c_back.b, 255);
  sdf_capsule (buf, hip_x, hip_y, knee_lx, knee_ly, FX (2.0), c_back.r, c_back.g, c_back.b, 255);
  sdf_capsule (buf, knee_lx, knee_ly, foot_lx, foot_ly, FX (1.8), c_back.r, c_back.g, c_back.b, 255);

  /* 5. Torso & Front limbs */
  sdf_capsule (buf, hip_x, hip_y, neck_x, neck_y, FX (2.2), c_body.r, c_body.g, c_body.b, 255);
  sdf_capsule (buf, hip_x, hip_y, knee_rx, knee_ry, FX (2.1), c_body.r, c_body.g, c_body.b, 255);
  sdf_capsule (buf, knee_rx, knee_ry, foot_rx, foot_ry, FX (1.9), c_body.r, c_body.g, c_body.b, 255);
  sdf_capsule (buf, sh_x, sh_y, elb_rx, elb_ry, FX (1.9), c_body.r, c_body.g, c_body.b, 255);
  sdf_capsule (buf, elb_rx, elb_ry, hand_rx, hand_ry, FX (1.7), c_body.r, c_body.g, c_body.b, 255);

  /* 6. Clean Head */
  sdf_circle (buf, head_x, head_y, head_r, c_head.r, c_head.g, c_head.b, 255);

  /* 7. Scarf collar at neck */
  sdf_capsule (buf, neck_x - FX (2.8), neck_y + FX (0.5),
               neck_x + FX (2.8), neck_y + FX (0.5), FX (2.0), c_scarf.r, c_scarf.g, c_scarf.b, 255);

  /* 8. Lightsaber & Slash Trail */
  if (p.saber_len > FX (0.5))
    {
      grub_int32_t sb_b = p.saber_ang >> FX_SHIFT;
      fx_t hx1 = hand_rx + fx_mul (fx_sin (sb_b), FX (5.0));
      fx_t hy1 = hand_ry - fx_mul (fx_cos (sb_b), FX (5.0));
      fx_t bx1 = hx1 + fx_mul (fx_sin (sb_b), p.saber_len);
      fx_t by1 = hy1 - fx_mul (fx_cos (sb_b), p.saber_len);

      /* Translucent slash trail arc */
      if (p.trail_alpha > FX (0.05))
        {
          int step;
          for (step = 0; step < 4; step++)
            {
              fx_t f = (step << 16) / 4;
              fx_t ang = fx_lerp (p.trail_ang, p.saber_ang, f);
              grub_int32_t ab = ang >> FX_SHIFT;
              fx_t tx0 = hand_rx + fx_mul (fx_sin (ab), FX (8.0));
              fx_t ty0 = hand_ry - fx_mul (fx_cos (ab), FX (8.0));
              fx_t tx1 = hand_rx + fx_mul (fx_sin (ab), p.saber_len + FX (4.0));
              fx_t ty1 = hand_ry - fx_mul (fx_cos (ab), p.saber_len + FX (4.0));
              grub_uint8_t ta = (grub_uint8_t) (((65 + step * 35) * p.trail_alpha) >> FX_SHIFT);
              sdf_capsule (buf, tx0, ty0, tx1, ty1, FX (2.2), c_sc_glow.r, c_sc_glow.g, c_sc_glow.b, ta);
            }
          draw_sparks (buf, bx1, by1, (grub_uint32_t) eff_ms, p.spark_amt);
        }

      /* Dark hilt */
      sdf_capsule (buf, hand_rx, hand_ry, hx1, hy1, FX (1.3), 30, 41, 59, 255);
      /* Outer halo + mid + core */
      sdf_capsule (buf, hx1, hy1, bx1, by1, FX (2.6), c_sc_glow.r, c_sc_glow.g, c_sc_glow.b, 115);
      sdf_capsule (buf, hx1, hy1, bx1, by1, FX (1.6), c_sc_glow.r, c_sc_glow.g, c_sc_glow.b, 195);
      sdf_capsule (buf, hx1, hy1, bx1, by1, FX (0.75), c_sc_core.r, c_sc_core.g, c_sc_core.b, 255);
    }

  /* 9. Energy Charge Sphere + Converging Particles */
  if (p.charge_amt > FX (0.05))
    {
      fx_t cx = (hand_lx + hand_rx) >> 1;
      fx_t cy = (hand_ly + hand_ry) >> 1;
      fx_t cr = FX (2.2) + fx_mul (FX (4.0), p.charge_amt);
      int k;
      sdf_circle (buf, cx, cy, cr + FX (2.5), c_beam.r, c_beam.g, c_beam.b, 105);
      sdf_circle (buf, cx, cy, cr, c_sc_glow.r, c_sc_glow.g, c_sc_glow.b, 200);
      sdf_circle (buf, cx, cy, fx_mul (cr, FX (0.48)), c_sc_core.r, c_sc_core.g, c_sc_core.b, 255);
      for (k = 0; k < 4; k++)
        {
          grub_int32_t pb = (grub_int32_t) ((eff_ms * 2 + k * 256) % 1024);
          fx_t pr = FX (11.0) - ((grub_int32_t) (((eff_ms / 18 + k * 3) % 10)) << 16);
          fx_t px = cx + fx_mul (fx_cos (pb), pr);
          fx_t py = cy + fx_mul (fx_sin (pb), pr);
          sdf_circle (buf, px, py, FX (0.9), c_spark.r, c_spark.g, c_spark.b, 210);
        }
    }

  /* 10. Power Beam Blast */
  if (p.blast_amt > FX (0.05))
    {
      fx_t bx0 = ((hand_lx + hand_rx) >> 1) + FX (2.0);
      fx_t by0 = (hand_ly + hand_ry) >> 1;
      fx_t bx1 = fx_lerp (bx0 + FX (10.0), FX (246.0), p.blast_amt);
      grub_uint8_t ba = (grub_uint8_t) ((255 * p.blast_amt) >> FX_SHIFT);
      sdf_capsule (buf, bx0, by0, bx1, by0, FX (5.4), c_beam.r, c_beam.g, c_beam.b, (grub_uint8_t) ((ba * 115) / 255));
      sdf_capsule (buf, bx0, by0, bx1, by0, FX (3.1), c_sc_glow.r, c_sc_glow.g, c_sc_glow.b, (grub_uint8_t) ((ba * 210) / 255));
      sdf_capsule (buf, bx0, by0, bx1, by0, FX (1.35), c_sc_core.r, c_sc_core.g, c_sc_core.b, ba);
      sdf_circle (buf, bx1, by0, FX (4.2), c_spark.r, c_spark.g, c_spark.b, ba);
      draw_sparks (buf, bx1, by0, (grub_uint32_t) eff_ms, p.spark_amt);
    }

  return s_stick_bmp;
}

#endif /* GRUBUI_STICKMAN_H */