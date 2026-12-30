/* view.c - Graphical menu interface MVC view. */
/*
 *  GRUB  --  GRand Unified Bootloader
 *  Copyright (C) 2008  Free Software Foundation, Inc.
 *
 *  GRUB is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  GRUB is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with GRUB.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <grub/types.h>
#include <grub/file.h>
#include <grub/misc.h>
#include <grub/mm.h>
#include <grub/err.h>
#include <grub/dl.h>
#include <grub/normal.h>
#include <grub/video.h>
#include <grub/gfxterm.h>
#include <grub/bitmap.h>
#include <grub/bitmap_scale.h>
#include <grub/term.h>
#include <grub/gfxwidgets.h>
#include <grub/time.h>
#include <grub/menu.h>
#include <grub/menu_viewer.h>
#include <grub/gfxmenu_view.h>
#include <grub/gui_string_util.h>
#include <grub/icon_manager.h>

extern void grub_gui_image_set_borrowed_bitmap (grub_gui_component_t comp,
                                                struct grub_video_bitmap *bmp);

static grub_gfxmenu_icon_manager_t g_grubui_big_icon_mgr = 0;

/* Static RAM cache for scaled wallpaper across submenu/refresh transitions. */
static struct grub_video_bitmap *s_cached_bg_bitmap = 0;
static char *s_cached_bg_theme = 0;
static int s_cached_bg_w = 0;
static int s_cached_bg_h = 0;

static struct grub_video_bitmap *s_preview_card_bmp = 0;

#include "grubui_config.h"
#include "grubui_stickman.h"
#include <grub/i18n.h>
#include <grub/charset.h>

static void
init_terminal (grub_gfxmenu_view_t view);
static void
init_background (grub_gfxmenu_view_t view);
static grub_gfxmenu_view_t term_view;

/* Create a new view object, loading the theme specified by THEME_PATH and
   associating MODEL with the view.  */
grub_gfxmenu_view_t
grub_gfxmenu_view_new (const char *theme_path,
		       int width, int height)
{
  grub_gfxmenu_view_t view;
  grub_font_t default_font;
  grub_video_rgba_color_t default_fg_color;
  grub_video_rgba_color_t default_bg_color;

  view = grub_malloc (sizeof (*view));
  if (! view)
    return 0;

  while (grub_gfxmenu_timeout_notifications)
    {
      struct grub_gfxmenu_timeout_notify *p;
      p = grub_gfxmenu_timeout_notifications;
      grub_gfxmenu_timeout_notifications = grub_gfxmenu_timeout_notifications->next;
      grub_free (p);
    }

  view->screen.x = 0;
  view->screen.y = 0;
  view->screen.width = width;
  view->screen.height = height;

  view->need_to_check_sanity = 1;
  view->terminal_border = 3;
  view->terminal_rect.width = view->screen.width * 7 / 10;
  view->terminal_rect.height = view->screen.height * 7 / 10;
  view->terminal_rect.x = view->screen.x + (view->screen.width
                                            - view->terminal_rect.width) / 2;
  view->terminal_rect.y = view->screen.y + (view->screen.height
                                            - view->terminal_rect.height) / 2;

  default_font = grub_font_get ("Unknown Regular 16");
  default_fg_color = grub_video_rgba_color_rgb (0, 0, 0);
  default_bg_color = grub_video_rgba_color_rgb (255, 255, 255);

  view->canvas = 0;

  view->title_font = default_font;
  view->message_font = default_font;
  view->terminal_font_name = grub_strdup ("Fixed 10");
  view->title_color = default_fg_color;
  view->message_color = default_bg_color;
  view->message_bg_color = default_fg_color;
  view->raw_desktop_image = 0;
  view->scaled_desktop_image = 0;
  view->desktop_image_scale_method = GRUB_VIDEO_BITMAP_SELECTION_METHOD_STRETCH;
  view->desktop_image_h_align = GRUB_VIDEO_BITMAP_H_ALIGN_CENTER;
  view->desktop_image_v_align = GRUB_VIDEO_BITMAP_V_ALIGN_CENTER;
  view->desktop_color = default_bg_color;
  view->terminal_box = grub_gfxmenu_create_box (0, 0);
  view->title_text = grub_strdup (_("GRUB Boot Menu"));
  view->progress_message_text = 0;
  view->theme_path = 0;

  /* Set the timeout bar's frame.  */
  view->progress_message_frame.width = view->screen.width * 4 / 5;
  view->progress_message_frame.height = 50;
  view->progress_message_frame.x = view->screen.x
    + (view->screen.width - view->progress_message_frame.width) / 2;
  view->progress_message_frame.y = view->screen.y
    + view->screen.height - 90 - 20 - view->progress_message_frame.height;

  if (grub_gfxmenu_view_load_theme (view, theme_path) != 0)
    {
      grub_gfxmenu_view_destroy (view);
      return 0;
    }

  return view;
}

/* Destroy the view object.  All used memory is freed.  */
void
grub_gfxmenu_view_destroy (grub_gfxmenu_view_t view)
{
  if (!view)
    return;
  while (grub_gfxmenu_timeout_notifications)
    {
      struct grub_gfxmenu_timeout_notify *p;
      p = grub_gfxmenu_timeout_notifications;
      grub_gfxmenu_timeout_notifications = grub_gfxmenu_timeout_notifications->next;
      grub_free (p);
    }
  grub_video_bitmap_destroy (view->raw_desktop_image);
  if (view->scaled_desktop_image != s_cached_bg_bitmap)
    grub_video_bitmap_destroy (view->scaled_desktop_image);
  if (view->terminal_box)
    view->terminal_box->destroy (view->terminal_box);
  grub_free (view->terminal_font_name);
  grub_free (view->title_text);
  grub_free (view->progress_message_text);
  grub_free (view->theme_path);
  if (view->menu_title_offset)
    grub_free (view->menu_title_offset);
  if (s_preview_card_bmp)
    {
      grub_video_bitmap_destroy (s_preview_card_bmp);
      s_preview_card_bmp = 0;
    }
  if (g_grubui_big_icon_mgr)
    {
      grub_gfxmenu_icon_manager_destroy (g_grubui_big_icon_mgr);
      g_grubui_big_icon_mgr = 0;
    }
  if (view->canvas)
    view->canvas->component.ops->destroy (view->canvas);
  grub_free (view);
}

static void
redraw_background (grub_gfxmenu_view_t view,
		   const grub_video_rect_t *bounds)
{
  if (view->scaled_desktop_image)
    {
      struct grub_video_bitmap *img = view->scaled_desktop_image;
      grub_video_blit_bitmap (img, GRUB_VIDEO_BLIT_REPLACE,
                              bounds->x, bounds->y,
			      bounds->x - view->screen.x,
			      bounds->y - view->screen.y,
			      bounds->width, bounds->height);
    }
  else
    {
      grub_video_fill_rect (grub_video_map_rgba_color (view->desktop_color),
                            bounds->x, bounds->y,
                            bounds->width, bounds->height);
    }
}

static void
draw_title (grub_gfxmenu_view_t view)
{
  if (! view->title_text)
    return;

  /* Center the title. */
  int title_width = grub_font_get_string_width (view->title_font,
                                                view->title_text);
  int x = (view->screen.width - title_width) / 2;
  int y = 40 + grub_font_get_ascent (view->title_font);
  grub_font_draw_string (view->title_text,
                         view->title_font,
                         grub_video_map_rgba_color (view->title_color),
                         x, y);
}

struct progress_value_data
{
  int visible;
  int start;
  int end;
  int value;
};

struct grub_gfxmenu_timeout_notify *grub_gfxmenu_timeout_notifications;

static void
update_timeouts (int visible, int start, int value, int end)
{
  struct grub_gfxmenu_timeout_notify *cur;

  for (cur = grub_gfxmenu_timeout_notifications; cur; cur = cur->next)
    cur->set_state (cur->self, visible, start, value, end);
}

static void
redraw_timeouts (struct grub_gfxmenu_view *view)
{
  struct grub_gfxmenu_timeout_notify *cur;

  for (cur = grub_gfxmenu_timeout_notifications; cur; cur = cur->next)
    {
      grub_video_rect_t bounds;
      cur->self->ops->get_bounds (cur->self, &bounds);
      grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
      grub_gfxmenu_view_redraw (view, &bounds);
    }
}

void 
grub_gfxmenu_print_timeout (int timeout, void *data)
{
  struct grub_gfxmenu_view *view = data;

  if (view->first_timeout == -1)
    view->first_timeout = timeout;

  update_timeouts (1, -view->first_timeout, -timeout, 0);
  redraw_timeouts (view);
  grub_video_swap_buffers ();
  if (view->double_repaint)
    redraw_timeouts (view);
}

void 
grub_gfxmenu_clear_timeout (void *data)
{
  struct grub_gfxmenu_view *view = data;

  update_timeouts (0, 1, 0, 0);
  redraw_timeouts (view);
  grub_video_swap_buffers ();
  if (view->double_repaint)
    redraw_timeouts (view);
}

static void
update_menu_visit (grub_gui_component_t component,
                   void *userdata)
{
  grub_gfxmenu_view_t view;
  view = userdata;
  if (component->ops->is_instance (component, "list"))
    {
      grub_gui_list_t list = (grub_gui_list_t) component;
      list->ops->set_view_info (list, view);
    }
}

struct grubui_preview_refs
{
  grub_gui_component_t bg;
  grub_gui_component_t box;
  grub_gui_component_t icon;
  grub_gui_component_t title;
  grub_gui_component_t main_title;
};

#define GRUBUI_BG_CACHE_MAX 32

struct grubui_bg_cache_entry
{
  char cls[64];
  struct grub_video_bitmap *bmp;
  grub_uint32_t last_used;
};

static struct grubui_bg_cache_entry s_bg_cache[GRUBUI_BG_CACHE_MAX];
static char *s_bg_cache_theme = 0;
static int s_bg_cache_w = 0;
static int s_bg_cache_h = 0;
static grub_uint32_t s_bg_lru_tick = 0;
static struct grub_video_bitmap *s_last_bg_bmp = 0;
static int s_bg_dirty = 0;
static int s_bg_pending = 0;
static int s_bg_pending_selected = -1;
static grub_uint64_t s_bg_pending_time_ms = 0;
static int s_bg_initial_draw = 0;

static void
grubui_bg_cache_clear (void)
{
  int i;
  for (i = 0; i < GRUBUI_BG_CACHE_MAX; i++)
    {
      if (s_bg_cache[i].bmp)
        grub_video_bitmap_destroy (s_bg_cache[i].bmp);
      s_bg_cache[i].bmp = 0;
      s_bg_cache[i].cls[0] = '\0';
      s_bg_cache[i].last_used = 0;
    }
  grub_free (s_bg_cache_theme);
  s_bg_cache_theme = 0;
  s_bg_cache_w = 0;
  s_bg_cache_h = 0;
  s_last_bg_bmp = 0;
}

static struct grub_video_bitmap *
grubui_bg_cache_find (const char *cls)
{
  int i;
  int max_slots = g_grubui_cfg.diag_cache_slots;
  if (max_slots < 1) max_slots = 1;
  if (max_slots > GRUBUI_BG_CACHE_MAX) max_slots = GRUBUI_BG_CACHE_MAX;
  if (! cls || ! cls[0])
    return 0;
  for (i = 0; i < max_slots; i++)
    {
      if (s_bg_cache[i].bmp && grub_strcmp (s_bg_cache[i].cls, cls) == 0)
        {
          s_bg_cache[i].last_used = ++s_bg_lru_tick;
          return s_bg_cache[i].bmp;
        }
    }
  return 0;
}

static void
grubui_bg_cache_insert (const char *cls, struct grub_video_bitmap *bmp)
{
  int i;
  int slot = -1;
  int max_slots = g_grubui_cfg.diag_cache_slots;
  grub_uint32_t oldest = 0xFFFFFFFFU;
  if (max_slots < 1) max_slots = 1;
  if (max_slots > GRUBUI_BG_CACHE_MAX) max_slots = GRUBUI_BG_CACHE_MAX;
  if (! cls || ! cls[0] || ! bmp)
    return;
  for (i = 0; i < max_slots; i++)
    {
      if (! s_bg_cache[i].bmp)
        {
          slot = i;
          break;
        }
      if (s_bg_cache[i].last_used < oldest)
        {
          oldest = s_bg_cache[i].last_used;
          slot = i;
        }
    }
  if (slot < 0)
    slot = 0;
  if (s_bg_cache[slot].bmp)
    grub_video_bitmap_destroy (s_bg_cache[slot].bmp);
  grub_strncpy (s_bg_cache[slot].cls, cls, sizeof (s_bg_cache[slot].cls) - 1);
  s_bg_cache[slot].cls[sizeof (s_bg_cache[slot].cls) - 1] = '\0';
  s_bg_cache[slot].bmp = bmp;
  s_bg_cache[slot].last_used = ++s_bg_lru_tick;
}

static struct grub_video_bitmap *
grubui_build_diagonal_bg (struct grub_video_bitmap *raw_bmp, int dst_w, int dst_h)
{
  struct grub_video_bitmap *dst = 0;
  grub_uint8_t *dst_data;
  const grub_uint8_t *src_data;
  int src_w, src_h, src_pitch, src_bpp;
  unsigned int r_pos, g_pos, b_pos;
  int dst_pitch;
  grub_int64_t x_top_q8;
  int x, y;

  if (! raw_bmp || dst_w <= 0 || dst_h <= 0)
    return 0;
  if (grub_video_bitmap_create (&dst, dst_w, dst_h,
                                GRUB_VIDEO_BLIT_FORMAT_RGBA_8888) != GRUB_ERR_NONE)
    {
      grub_errno = GRUB_ERR_NONE;
      return 0;
    }

  src_w = (int) raw_bmp->mode_info.width;
  src_h = (int) raw_bmp->mode_info.height;
  src_pitch = (int) raw_bmp->mode_info.pitch;
  src_bpp = (int) raw_bmp->mode_info.bytes_per_pixel;
  r_pos = raw_bmp->mode_info.red_field_pos;
  g_pos = raw_bmp->mode_info.green_field_pos;
  b_pos = raw_bmp->mode_info.blue_field_pos;
  src_data = (const grub_uint8_t *) raw_bmp->data;
  dst_data = (grub_uint8_t *) dst->data;
  dst_pitch = (int) dst->mode_info.pitch;

  if (src_w <= 0 || src_h <= 0 || src_bpp < 3)
    {
      grub_video_bitmap_destroy (dst);
      return 0;
    }

  x_top_q8 = (41 * (grub_int64_t) dst_w * 256) / 45;
  grubui_rgb_t lc = g_grubui_cfg.diag_line_color;
  int lw = g_grubui_cfg.diag_line_width;
  int lglow = g_grubui_cfg.diag_line_glow;
  int vig_max = (g_grubui_cfg.diag_vignette_strength * 256) / 100;
  grub_int64_t core_q8 = (grub_int64_t) lw * 128;
  grub_int64_t halo_q8 = (lw > 0 && lglow) ? 384 : 0;

  for (y = 0; y < dst_h; y++)
    {
      grub_uint8_t *row_dst = dst_data + y * dst_pitch;
      int sy = (int) (((grub_int64_t) y * src_h) / dst_h);
      const grub_uint8_t *row_src;
      grub_int64_t diag_x_q8;
      int vig_y = 256;

      if (sy >= src_h)
        sy = src_h - 1;
      row_src = src_data + sy * src_pitch;
      diag_x_q8 = (x_top_q8 * (grub_int64_t) (dst_h - y)) / dst_h;

      if (vig_max > 0 && y > (dst_h * 82) / 100)
        {
          int dy = y - (dst_h * 82) / 100;
          int span = (dst_h * 18) / 100;
          if (span > 0)
            vig_y = 256 - (dy * vig_max) / span;
        }

      for (x = 0; x < dst_w; x++)
        {
          grub_int64_t dist_q8 = ((grub_int64_t) x * 256) - diag_x_q8;
          grub_uint8_t *px = row_dst + x * 4;

          if (lw == 0 && vig_max == 0)
            {
              int sx = (int) (((grub_int64_t) x * src_w) / dst_w);
              const grub_uint8_t *sp;
              grub_uint32_t raw_val = 0;
              if (sx >= src_w)
                sx = src_w - 1;
              sp = row_src + sx * src_bpp;
              if (src_bpp == 4)
                raw_val = *(const grub_uint32_t *) sp;
              else
                raw_val = (grub_uint32_t) sp[0]
                          | ((grub_uint32_t) sp[1] << 8)
                          | ((grub_uint32_t) sp[2] << 16);
              px[0] = (grub_uint8_t) ((raw_val >> r_pos) & 0xFF);
              px[1] = (grub_uint8_t) ((raw_val >> g_pos) & 0xFF);
              px[2] = (grub_uint8_t) ((raw_val >> b_pos) & 0xFF);
              px[3] = 255;
              continue;
            }

          if (dist_q8 < -halo_q8 - 128)
            {
              px[0] = 0;
              px[1] = 0;
              px[2] = 0;
              px[3] = 0;
            }
          else
            {
              int sx = (int) (((grub_int64_t) x * src_w) / dst_w);
              const grub_uint8_t *sp;
              grub_uint32_t raw_val = 0;
              int sr, sg, sb;

              if (sx >= src_w)
                sx = src_w - 1;
              sp = row_src + sx * src_bpp;
              if (src_bpp == 4)
                raw_val = *(const grub_uint32_t *) sp;
              else
                raw_val = (grub_uint32_t) sp[0]
                          | ((grub_uint32_t) sp[1] << 8)
                          | ((grub_uint32_t) sp[2] << 16);

              sr = (int) ((raw_val >> r_pos) & 0xFF);
              sg = (int) ((raw_val >> g_pos) & 0xFF);
              sb = (int) ((raw_val >> b_pos) & 0xFF);

              /* Subtle edge/bottom vignette */
              if (vig_max > 0 && dist_q8 < 12288 && dist_q8 > core_q8 + 128)
                {
                  int vig_min = 256 - ((vig_max * 2) / 3);
                  int vig_x = vig_min + (int) (((dist_q8 - core_q8) * (256 - vig_min)) / 12288);
                  if (vig_x > 256) vig_x = 256;
                  sr = (sr * vig_x) >> 8;
                  sg = (sg * vig_x) >> 8;
                  sb = (sb * vig_x) >> 8;
                }
              if (vig_y < 256)
                {
                  sr = (sr * vig_y) >> 8;
                  sg = (sg * vig_y) >> 8;
                  sb = (sb * vig_y) >> 8;
                }

              if (lw == 0)
                {
                  if (dist_q8 < 0)
                    {
                      int a = (int) (((128 + dist_q8) * 255) / 128);
                      if (a < 0) a = 0;
                      if (a > 255) a = 255;
                      px[0] = (grub_uint8_t) sr;
                      px[1] = (grub_uint8_t) sg;
                      px[2] = (grub_uint8_t) sb;
                      px[3] = (grub_uint8_t) a;
                    }
                  else
                    {
                      px[0] = (grub_uint8_t) sr;
                      px[1] = (grub_uint8_t) sg;
                      px[2] = (grub_uint8_t) sb;
                      px[3] = 255;
                    }
                }
              else if (dist_q8 < 0)
                {
                  grub_int64_t span = halo_q8 + 128;
                  int a = (int) (((span + dist_q8) * 255) / span);
                  if (a < 0) a = 0;
                  if (a > 255) a = 255;
                  px[0] = lc.r;
                  px[1] = lc.g;
                  px[2] = lc.b;
                  px[3] = (grub_uint8_t) a;
                }
              else if (dist_q8 <= core_q8)
                {
                  px[0] = lc.r;
                  px[1] = lc.g;
                  px[2] = lc.b;
                  px[3] = 255;
                }
              else if (dist_q8 <= core_q8 + 256)
                {
                  int t = (int) (dist_q8 - core_q8);
                  int inv = 256 - t;
                  px[0] = (grub_uint8_t) ((lc.r * inv + sr * t) >> 8);
                  px[1] = (grub_uint8_t) ((lc.g * inv + sg * t) >> 8);
                  px[2] = (grub_uint8_t) ((lc.b * inv + sb * t) >> 8);
                  px[3] = 255;
                }
              else
                {
                  px[0] = (grub_uint8_t) sr;
                  px[1] = (grub_uint8_t) sg;
                  px[2] = (grub_uint8_t) sb;
                  px[3] = 255;
                }
            }
        }
    }

  return dst;
}

static struct grub_video_bitmap *
grubui_try_load_wallpaper_for_class (const char *theme_dir, const char *cls,
                                     int dst_w, int dst_h)
{
  char path[512];
  struct grub_video_bitmap *raw_bmp = 0;
  struct grub_video_bitmap *diag_bmp = 0;
  const char *exts[2] = { "jpg", "png" };
  int i;

  if (! theme_dir || ! cls || ! cls[0])
    return 0;

  for (i = 0; i < 2; i++)
    {
      grub_snprintf (path, sizeof (path), "%s/wallpapers/%s.%s",
                     theme_dir, cls, exts[i]);
      if (grub_video_bitmap_load (&raw_bmp, path) == GRUB_ERR_NONE && raw_bmp)
        {
          if (g_grubui_cfg.diag_line_width == 0
              && g_grubui_cfg.diag_vignette_strength == 0
              && (int) raw_bmp->mode_info.width == dst_w
              && (int) raw_bmp->mode_info.height == dst_h)
            return raw_bmp;
          diag_bmp = grubui_build_diagonal_bg (raw_bmp, dst_w, dst_h);
          grub_video_bitmap_destroy (raw_bmp);
          if (diag_bmp)
            return diag_bmp;
        }
      grub_errno = GRUB_ERR_NONE;
      raw_bmp = 0;
    }
  return 0;
}

static struct grub_video_bitmap *
grubui_get_diagonal_bg (grub_gfxmenu_view_t view, grub_menu_entry_t entry,
                        int dst_w, int dst_h)
{
  char theme_dir[256];
  char *slash;
  struct grub_menu_entry_class *c;
  const char *primary_cls = "default";
  struct grub_video_bitmap *bmp = 0;

  if (! view || ! view->theme_path || dst_w <= 0 || dst_h <= 0)
    return 0;

  grubui_config_load (view->theme_path);
  if (! g_grubui_cfg.diag_enabled)
    return 0;

  if (! s_bg_cache_theme
      || grub_strcmp (view->theme_path, s_bg_cache_theme) != 0
      || s_bg_cache_w != dst_w || s_bg_cache_h != dst_h)
    {
      grubui_bg_cache_clear ();
      s_bg_cache_theme = grub_strdup (view->theme_path);
      s_bg_cache_w = dst_w;
      s_bg_cache_h = dst_h;
    }

  if (entry && entry->classes && entry->classes->name && entry->classes->name[0])
    primary_cls = entry->classes->name;

  bmp = grubui_bg_cache_find (primary_cls);
  if (bmp)
    return bmp;

  grub_strncpy (theme_dir, view->theme_path, sizeof (theme_dir) - 1);
  theme_dir[sizeof (theme_dir) - 1] = '\0';
  slash = grub_strrchr (theme_dir, '/');
  if (slash)
    *slash = '\0';

  if (entry)
    {
      for (c = entry->classes; c; c = c->next)
        {
          if (! c->name || ! c->name[0])
            continue;
          bmp = grubui_try_load_wallpaper_for_class (theme_dir, c->name,
                                                     dst_w, dst_h);
          if (bmp)
            {
              grubui_bg_cache_insert (primary_cls, bmp);
              return bmp;
            }
        }
    }

  bmp = grubui_bg_cache_find ("default");
  if (! bmp)
    {
      char def_name[64];
      char *dot;
      grub_strncpy (def_name, g_grubui_cfg.diag_default_wallpaper, sizeof (def_name) - 1);
      def_name[sizeof (def_name) - 1] = '\0';
      dot = grub_strrchr (def_name, '.');
      if (dot)
        *dot = '\0';
      if (! def_name[0])
        grub_strncpy (def_name, "default", sizeof (def_name) - 1);
      bmp = grubui_try_load_wallpaper_for_class (theme_dir, def_name,
                                                 dst_w, dst_h);
      if (! bmp && grub_strcmp (def_name, "default") != 0)
        bmp = grubui_try_load_wallpaper_for_class (theme_dir, "default",
                                                   dst_w, dst_h);
      if (bmp)
        grubui_bg_cache_insert ("default", bmp);
    }
  return bmp;
}

static struct grub_video_bitmap *
grubui_build_preview_card (struct grub_video_bitmap *icon_bmp,
                           int card_w, int card_h)
{
  struct grub_video_bitmap *card = 0;
  grub_uint8_t *dst_data;
  int dst_pitch;
  int rad = g_grubui_cfg.card_border_radius;
  int bg_a = g_grubui_cfg.card_bg_alpha;
  grubui_rgb_t bg_c = g_grubui_cfg.card_bg_color;
  grubui_rgb_t ac_c = g_grubui_cfg.accent_color;
  int x, y;

  if (card_w <= 16 || card_h <= 16)
    return 0;
  if (rad < 0) rad = 0;
  if (rad > card_w / 2 - 2) rad = card_w / 2 - 2;
  if (rad > card_h / 2 - 2) rad = card_h / 2 - 2;
  if (bg_a < 0) bg_a = 0;
  if (bg_a > 255) bg_a = 255;

  if (grub_video_bitmap_create (&card, card_w, card_h,
                                GRUB_VIDEO_BLIT_FORMAT_RGBA_8888) != GRUB_ERR_NONE)
    {
      grub_errno = GRUB_ERR_NONE;
      return 0;
    }

  dst_data = (grub_uint8_t *) card->data;
  dst_pitch = (int) card->mode_info.pitch;

  for (y = 0; y < card_h; y++)
    {
      grub_uint8_t *row = dst_data + y * dst_pitch;
      int dy_c = 0;
      int in_cy = 0;
      if (y < rad)
        {
          dy_c = rad - y;
          in_cy = 1;
        }
      else if (y >= card_h - rad)
        {
          dy_c = y - (card_h - 1 - rad);
          in_cy = 1;
        }

      for (x = 0; x < card_w; x++)
        {
          grub_uint8_t *px = row + x * 4;
          int dx_c = 0;
          int in_cx = 0;
          int r_out = bg_c.r, g_out = bg_c.g, b_out = bg_c.b, a_out = bg_a;

          if (x < rad)
            {
              dx_c = rad - x;
              in_cx = 1;
            }
          else if (x >= card_w - rad)
            {
              dx_c = x - (card_w - 1 - rad);
              in_cx = 1;
            }

          if (in_cx && in_cy)
            {
              int d2_16 = (dx_c * 4) * (dx_c * 4) + (dy_c * 4) * (dy_c * 4);
              int r_outer = rad * 4;
              int r_inner = (rad > 2) ? (rad - 2) * 4 : 0;
              int dist = (int) isqrt64 ((grub_uint64_t) d2_16);
              if (dist > r_outer + 2)
                {
                  r_out = 0; g_out = 0; b_out = 0; a_out = 0;
                }
              else if (dist > r_outer - 2)
                {
                  int cov = ((r_outer + 2 - dist) * 255) / 4;
                  if (cov < 0) cov = 0;
                  if (cov > 255) cov = 255;
                  r_out = ac_c.r; g_out = ac_c.g; b_out = ac_c.b; a_out = cov;
                }
              else if (dist >= r_inner)
                {
                  r_out = ac_c.r; g_out = ac_c.g; b_out = ac_c.b; a_out = 255;
                }
              else if (dist >= r_inner - 2)
                {
                  int t = ((r_inner - dist) * 256) / 2;
                  int inv = 256 - t;
                  r_out = (ac_c.r * inv + bg_c.r * t) >> 8;
                  g_out = (ac_c.g * inv + bg_c.g * t) >> 8;
                  b_out = (ac_c.b * inv + bg_c.b * t) >> 8;
                  a_out = (255 * inv + bg_a * t) >> 8;
                }
            }
          else
            {
              if (x < 2 || x >= card_w - 2 || y < 2 || y >= card_h - 2)
                {
                  r_out = ac_c.r; g_out = ac_c.g; b_out = ac_c.b; a_out = 255;
                }
              else if (y == 2 && x >= rad && x < card_w - rad)
                {
                  /* Subtle inner top highlight */
                  r_out = (bg_c.r * 220 + ac_c.r * 36) >> 8;
                  g_out = (bg_c.g * 220 + ac_c.g * 36) >> 8;
                  b_out = (bg_c.b * 220 + ac_c.b * 36) >> 8;
                  a_out = (bg_a + 24 > 255) ? 255 : (bg_a + 24);
                }
            }

          px[0] = (grub_uint8_t) r_out;
          px[1] = (grub_uint8_t) g_out;
          px[2] = (grub_uint8_t) b_out;
          px[3] = (grub_uint8_t) a_out;
        }
    }

  /* Blit centered icon with Porter-Duff src-over alpha blending */
  if (icon_bmp && icon_bmp->data)
    {
      int iw = (int) icon_bmp->mode_info.width;
      int ih = (int) icon_bmp->mode_info.height;
      int ipitch = (int) icon_bmp->mode_info.pitch;
      int ibpp = (int) icon_bmp->mode_info.bytes_per_pixel;
      unsigned int r_pos = icon_bmp->mode_info.red_field_pos;
      unsigned int g_pos = icon_bmp->mode_info.green_field_pos;
      unsigned int b_pos = icon_bmp->mode_info.blue_field_pos;
      unsigned int a_pos = icon_bmp->mode_info.reserved_field_pos;
      int has_alpha = (icon_bmp->mode_info.reserved_mask_size > 0);
      const grub_uint8_t *idata = (const grub_uint8_t *) icon_bmp->data;
      int ox = (card_w - iw) / 2;
      int oy = 18;
      int iy, ix;

      if (ibpp >= 3)
        {
          for (iy = 0; iy < ih; iy++)
            {
              int dy = oy + iy;
              const grub_uint8_t *srow;
              grub_uint8_t *drow;
              if (dy < 2 || dy >= card_h - 2)
                continue;
              srow = idata + iy * ipitch;
              drow = dst_data + dy * dst_pitch;
              for (ix = 0; ix < iw; ix++)
                {
                  int dx = ox + ix;
                  const grub_uint8_t *sp;
                  grub_uint8_t *dp;
                  grub_uint32_t raw_val = 0;
                  int sr, sg, sb, sa, da, inv, out_a;
                  if (dx < 2 || dx >= card_w - 2)
                    continue;
                  sp = srow + ix * ibpp;
                  if (ibpp == 4)
                    raw_val = *(const grub_uint32_t *) sp;
                  else
                    raw_val = (grub_uint32_t) sp[0]
                              | ((grub_uint32_t) sp[1] << 8)
                              | ((grub_uint32_t) sp[2] << 16);
                  sr = (int) ((raw_val >> r_pos) & 0xFF);
                  sg = (int) ((raw_val >> g_pos) & 0xFF);
                  sb = (int) ((raw_val >> b_pos) & 0xFF);
                  sa = has_alpha ? (int) ((raw_val >> a_pos) & 0xFF) : 255;
                  if (sa == 0)
                    continue;
                  dp = drow + dx * 4;
                  if (sa == 255)
                    {
                      dp[0] = (grub_uint8_t) sr;
                      dp[1] = (grub_uint8_t) sg;
                      dp[2] = (grub_uint8_t) sb;
                      dp[3] = 255;
                    }
                  else
                    {
                      da = dp[3];
                      inv = 255 - sa;
                      out_a = sa + (da * inv) / 255;
                      if (out_a > 0)
                        {
                          int dr = dp[0], dg = dp[1], db = dp[2];
                          dp[0] = (grub_uint8_t) ((sr * sa + ((dr * da * inv) / 255)) / out_a);
                          dp[1] = (grub_uint8_t) ((sg * sa + ((dg * da * inv) / 255)) / out_a);
                          dp[2] = (grub_uint8_t) ((sb * sa + ((db * da * inv) / 255)) / out_a);
                          dp[3] = (grub_uint8_t) out_a;
                        }
                    }
                }
            }
        }
    }

  return card;
}

static void
grubui_find_preview_visit (grub_gui_component_t component, void *userdata)
{
  struct grubui_preview_refs *refs = userdata;
  const char *cid;
  if (! component || ! component->ops || ! component->ops->get_id)
    return;
  cid = component->ops->get_id (component);
  if (! cid)
    return;
  if (grub_strcmp (cid, "__grubui_preview_bg__") == 0)
    refs->bg = component;
  else if (grub_strcmp (cid, "__grubui_preview_box__") == 0)
    refs->box = component;
  else if (grub_strcmp (cid, "__grubui_preview_icon__") == 0)
    refs->icon = component;
  else if (grub_strcmp (cid, "__grubui_preview_title__") == 0)
    refs->title = component;
  else if (grub_strcmp (cid, "__grubui_title__") == 0)
    refs->main_title = component;
}

static void
grubui_format_preview_title (const char *src, char *dst, grub_size_t dst_size,
                            int max_chars)
{
  grub_size_t len;
  int cp_total = 0;
  int cp_limit;
  const char *p;
  char *out = dst;
  grub_size_t rem = dst_size;

  if (! dst || dst_size == 0)
    return;
  dst[0] = '\0';
  if (! src)
    return;

  len = grub_strlen (src);
  if (len >= 4 && grub_strcmp (src + len - 4, " -->") == 0)
    len -= 4;

  for (grub_size_t i = 0; i < len; i++)
    {
      if (((unsigned char) src[i] & 0xC0) != 0x80)
        cp_total++;
    }

  cp_limit = (cp_total > max_chars && max_chars > 3) ? (max_chars - 3) : max_chars;
  p = src;
  int cp_cur = 0;
  while ((grub_size_t) (p - src) < len && rem > 1)
    {
      unsigned char ch = (unsigned char) *p;
      if ((ch & 0xC0) != 0x80)
        {
          if (cp_cur >= cp_limit)
            break;
          cp_cur++;
        }
      *out++ = *p++;
      rem--;
    }

  if (cp_total > max_chars && rem > 3)
    {
      *out++ = '.';
      *out++ = '.';
      *out++ = '.';
    }
  *out = '\0';
}

static void
grubui_resolve_component_bounds (grub_gfxmenu_view_t view,
                                 grub_gui_component_t comp,
                                 grub_video_rect_t *bounds)
{
  comp->ops->get_bounds (comp, bounds);
  if ((int) bounds->width <= 0 || (int) bounds->height <= 0)
    {
      signed x = grub_fixed_sfs_multiply (view->screen.width, comp->xfrac) + comp->x;
      signed y = grub_fixed_sfs_multiply (view->screen.height, comp->yfrac) + comp->y;
      signed w = grub_fixed_sfs_multiply (view->screen.width, comp->wfrac) + comp->w;
      signed h = grub_fixed_sfs_multiply (view->screen.height, comp->hfrac) + comp->h;
      if (w <= 0) w = 32;
      if (h <= 0) h = 32;
      if (x < 0) x = 0;
      if (y < 0) y = 0;
      if (x + w >= (signed) view->screen.width)
        w = (signed) view->screen.width - x;
      if (y + h >= (signed) view->screen.height)
        h = (signed) view->screen.height - y;
      bounds->x = (unsigned) x;
      bounds->y = (unsigned) y;
      bounds->width = (unsigned) (w > 0 ? w : 32);
      bounds->height = (unsigned) (h > 0 ? h : 32);
    }
}

static void
update_grubui_preview (grub_gfxmenu_view_t view)
{
  struct grubui_preview_refs refs = { 0, 0, 0, 0, 0 };
  grub_menu_entry_t entry;
  if (! view || ! view->canvas || ! view->menu || view->menu->size <= 0)
    return;
  if (view->theme_path)
    grubui_config_load (view->theme_path);
  if (view->selected < 0 || view->selected >= view->menu->size)
    return;
  grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                grubui_find_preview_visit, &refs);
  if (refs.main_title && g_grubui_cfg.title_text[0])
    refs.main_title->ops->set_property (refs.main_title, "raw_text",
                                        g_grubui_cfg.title_text);
  if (! refs.bg && ! refs.icon && ! refs.title)
    return;
  entry = grub_menu_get_entry (view->menu, view->selected);
  if (! entry)
    return;
  if (refs.bg && view->theme_path)
    {
      grub_video_rect_t bg_bounds;
      struct grub_video_bitmap *bg_bmp = 0;
      if (g_grubui_cfg.diag_enabled)
        {
          const char *primary_cls = "default";
          grubui_resolve_component_bounds (view, refs.bg, &bg_bounds);
          if (entry->classes && entry->classes->name && entry->classes->name[0])
            primary_cls = entry->classes->name;
          if (! s_bg_cache_theme
              || grub_strcmp (view->theme_path, s_bg_cache_theme) != 0
              || s_bg_cache_w != (int) bg_bounds.width
              || s_bg_cache_h != (int) bg_bounds.height)
            {
              bg_bmp = grubui_get_diagonal_bg (view, entry,
                                               bg_bounds.width, bg_bounds.height);
              s_bg_pending = 0;
            }
          else
            {
              bg_bmp = grubui_bg_cache_find (primary_cls);
              if (bg_bmp || s_bg_initial_draw || ! s_last_bg_bmp)
                {
                  if (! bg_bmp)
                    bg_bmp = grubui_get_diagonal_bg (view, entry,
                                                     bg_bounds.width, bg_bounds.height);
                  s_bg_pending = 0;
                }
              else
                {
                  s_bg_pending = 1;
                  s_bg_pending_selected = view->selected;
                  s_bg_pending_time_ms = grub_get_time_ms ();
                  bg_bmp = s_last_bg_bmp;
                }
            }
        }
      grub_gui_image_set_borrowed_bitmap (refs.bg, bg_bmp);
      if (bg_bmp != s_last_bg_bmp)
        {
          s_last_bg_bmp = bg_bmp;
          s_bg_dirty = view->double_repaint ? 2 : 1;
        }
    }
  if (refs.icon && view->theme_path)
    {
      struct grub_video_bitmap *bmp = 0;
      struct grub_video_bitmap *card_bmp = 0;
      if (g_grubui_cfg.preview_enabled)
        {
          grub_video_rect_t ibounds;
          int cw, ch;
          int isz = g_grubui_cfg.preview_icon_size;
          if (! g_grubui_big_icon_mgr)
            {
              g_grubui_big_icon_mgr = grub_gfxmenu_icon_manager_new ();
              if (g_grubui_big_icon_mgr)
                {
                  grub_gfxmenu_icon_manager_set_theme_path (g_grubui_big_icon_mgr,
                                                            view->theme_path);
                  grub_gfxmenu_icon_manager_set_icon_size (g_grubui_big_icon_mgr,
                                                           isz, isz);
                  grub_gfxmenu_icon_manager_set_subdir (g_grubui_big_icon_mgr,
                                                        "icons_big/");
                }
            }
          if (g_grubui_big_icon_mgr)
            bmp = grub_gfxmenu_icon_manager_get_icon (g_grubui_big_icon_mgr, entry);
          grubui_resolve_component_bounds (view, refs.icon, &ibounds);
          cw = ((int) ibounds.width > 0) ? (int) ibounds.width : g_grubui_cfg.preview_card_width;
          ch = ((int) ibounds.height > 0) ? (int) ibounds.height : g_grubui_cfg.preview_card_height;
          card_bmp = grubui_build_preview_card (bmp, cw, ch);
        }
      grub_gui_image_set_borrowed_bitmap (refs.icon, card_bmp);
      if (s_preview_card_bmp)
        grub_video_bitmap_destroy (s_preview_card_bmp);
      s_preview_card_bmp = card_bmp;
    }
  if (refs.title)
    {
      refs.title->ops->set_property (refs.title, "color", "#FFFFFF");
      if (g_grubui_cfg.preview_enabled && g_grubui_cfg.preview_show_title && entry->title)
        {
          char title_buf[128];
          grubui_format_preview_title (entry->title, title_buf, sizeof (title_buf),
                                       g_grubui_cfg.preview_max_title_chars);
          refs.title->ops->set_property (refs.title, "raw_text", title_buf);
        }
      else
        {
          refs.title->ops->set_property (refs.title, "raw_text", "");
        }
    }
}

static void
redraw_grubui_preview (grub_gfxmenu_view_t view)
{
  struct grubui_preview_refs refs = { 0, 0, 0, 0, 0 };
  grub_video_rect_t bounds;
  if (! view || ! view->canvas)
    return;
  grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                grubui_find_preview_visit, &refs);
  if (s_bg_dirty > 0 && refs.bg)
    {
      refs.bg->ops->get_bounds (refs.bg, &bounds);
      grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
      grub_gfxmenu_view_redraw (view, &bounds);
      s_bg_dirty--;
      if (refs.icon)
        {
          refs.icon->ops->get_bounds (refs.icon, &bounds);
          grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
          grub_gfxmenu_view_redraw (view, &bounds);
        }
      return;
    }
  if (refs.icon)
    {
      refs.icon->ops->get_bounds (refs.icon, &bounds);
      grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
      grub_gfxmenu_view_redraw (view, &bounds);
    }
  else if (refs.title)
    {
      refs.title->ops->get_bounds (refs.title, &bounds);
      grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
      grub_gfxmenu_view_redraw (view, &bounds);
    }
}

static void
grubui_find_stickman_visit (grub_gui_component_t component, void *userdata)
{
  grub_gui_component_t *out = userdata;
  const char *cid;
  if (! component || ! component->ops || ! component->ops->get_id)
    return;
  cid = component->ops->get_id (component);
  if (cid && grub_strcmp (cid, "__grubui_stickman__") == 0)
    *out = component;
}

static grub_uint64_t s_last_stick_tick_ms = 0;

static void
grubui_update_stickman (grub_gfxmenu_view_t view)
{
  grub_gui_component_t stick = 0;
  struct grub_video_bitmap *bmp;
  if (! view || ! view->canvas)
    return;
  if (view->theme_path)
    grubui_config_load (view->theme_path);
  grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                grubui_find_stickman_visit, &stick);
  if (! stick)
    return;
  bmp = grubui_stickman_render (grub_get_time_ms ());
  grub_gui_image_set_borrowed_bitmap (stick, bmp);
}

void
grub_gfxmenu_animate_tick (void *data)
{
  grub_gfxmenu_view_t view = data;
  grub_gui_component_t stick = 0;
  grub_video_rect_t bounds;
  struct grub_video_bitmap *bmp;
  grub_uint64_t now_ms;
  unsigned int min_step_ms;
  if (! view || ! view->canvas)
    return;
  if (view->theme_path)
    grubui_config_load (view->theme_path);
  now_ms = grub_get_time_ms ();

  if (s_bg_pending && g_grubui_cfg.diag_enabled && view->theme_path
      && view->menu && view->selected == s_bg_pending_selected
      && view->selected >= 0 && view->selected < view->menu->size
      && (now_ms - s_bg_pending_time_ms) >= 100)
    {
      struct grubui_preview_refs refs = { 0, 0, 0, 0, 0 };
      grub_menu_entry_t entry = grub_menu_get_entry (view->menu, view->selected);
      s_bg_pending = 0;
      s_bg_pending_selected = -1;
      grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                    grubui_find_preview_visit, &refs);
      if (entry && refs.bg)
        {
          grub_video_rect_t bg_bounds;
          struct grub_video_bitmap *bg_bmp;
          grubui_resolve_component_bounds (view, refs.bg, &bg_bounds);
          bg_bmp = grubui_get_diagonal_bg (view, entry,
                                           bg_bounds.width, bg_bounds.height);
          grub_gui_image_set_borrowed_bitmap (refs.bg, bg_bmp);
          if (bg_bmp != s_last_bg_bmp)
            {
              s_last_bg_bmp = bg_bmp;
              s_bg_dirty = 0;
              grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
              grub_gfxmenu_view_redraw (view, &bg_bounds);
              grub_video_swap_buffers ();
              if (view->double_repaint)
                {
                  grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
                  grub_gfxmenu_view_redraw (view, &bg_bounds);
                }
            }
        }
    }

  if (! g_grubui_cfg.stick_enabled)
    return;
  min_step_ms = (g_grubui_cfg.stick_fps > 0) ? (1000U / (unsigned int) g_grubui_cfg.stick_fps) : 16U;
  if (s_last_stick_tick_ms != 0 && (now_ms - s_last_stick_tick_ms) < min_step_ms)
    return;
  s_last_stick_tick_ms = now_ms;
  grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                grubui_find_stickman_visit, &stick);
  if (! stick)
    return;
  bmp = grubui_stickman_render (now_ms);
  if (! bmp)
    return;
  grub_gui_image_set_borrowed_bitmap (stick, bmp);
  stick->ops->get_bounds (stick, &bounds);
  grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
  grub_gfxmenu_view_redraw (view, &bounds);
  grub_video_swap_buffers ();
  if (view->double_repaint)
    {
      grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
      grub_gfxmenu_view_redraw (view, &bounds);
    }
}

/* Update any boot menu components with the current menu model and
   theme path.  */
static void
update_menu_components (grub_gfxmenu_view_t view)
{
  grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                update_menu_visit, view);
  update_grubui_preview (view);
  grubui_update_stickman (view);
}

static void
refresh_menu_visit (grub_gui_component_t component,
              void *userdata)
{
  grub_gfxmenu_view_t view;
  view = userdata;
  if (component->ops->is_instance (component, "list"))
    {
      grub_gui_list_t list = (grub_gui_list_t) component;
      list->ops->refresh_list (list, view);
    }
}

/* Refresh list information (useful for submenus) */
static void
refresh_menu_components (grub_gfxmenu_view_t view)
{
  grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                refresh_menu_visit, view);
}

static void
draw_message (grub_gfxmenu_view_t view)
{
  char *text = view->progress_message_text;
  grub_video_rect_t f = view->progress_message_frame;
  if (! text)
    return;

  grub_font_t font = view->message_font;
  grub_video_color_t color = grub_video_map_rgba_color (view->message_color);

  /* Border.  */
  grub_video_fill_rect (color,
                        f.x-1, f.y-1, f.width+2, f.height+2);
  /* Fill.  */
  grub_video_fill_rect (grub_video_map_rgba_color (view->message_bg_color),
                        f.x, f.y, f.width, f.height);

  /* Center the text. */
  int text_width = grub_font_get_string_width (font, text);
  int x = f.x + (f.width - text_width) / 2;
  int y = (f.y + (f.height - grub_font_get_descent (font)) / 2
           + grub_font_get_ascent (font) / 2);
  grub_font_draw_string (text, font, color, x, y);
}

void
grub_gfxmenu_view_redraw (grub_gfxmenu_view_t view,
			  const grub_video_rect_t *region)
{
  if (grub_video_have_common_points (&view->terminal_rect, region))
    grub_gfxterm_schedule_repaint ();

  grub_video_set_active_render_target (GRUB_VIDEO_RENDER_TARGET_DISPLAY);
  grub_video_area_status_t area_status;
  grub_video_get_area_status (&area_status);
  if (area_status == GRUB_VIDEO_AREA_ENABLED)
    grub_video_set_region (region->x, region->y,
                           region->width, region->height);

  redraw_background (view, region);
  if (view->canvas)
    view->canvas->component.ops->paint (view->canvas, region);
  draw_title (view);
  if (grub_video_have_common_points (&view->progress_message_frame, region))
    draw_message (view);

  if (area_status == GRUB_VIDEO_AREA_ENABLED)
    grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
}

void
grub_gfxmenu_view_draw (grub_gfxmenu_view_t view)
{
  init_terminal (view);

  init_background (view);

  refresh_menu_components (view);
  s_bg_initial_draw = 1;
  s_bg_pending = 0;
  s_bg_pending_selected = -1;
  update_menu_components (view);
  s_bg_initial_draw = 0;

  grub_video_set_area_status (GRUB_VIDEO_AREA_DISABLED);
  grub_gfxmenu_view_redraw (view, &view->screen);
  grub_video_swap_buffers ();
  if (view->double_repaint)
    {
      grub_video_set_area_status (GRUB_VIDEO_AREA_DISABLED);
      grub_gfxmenu_view_redraw (view, &view->screen);
    }

}

static void
grubui_get_screen_bounds (grub_gui_component_t component,
                         grub_video_rect_t *bounds)
{
  grub_gui_component_t p;
  component->ops->get_bounds (component, bounds);
  p = component->ops->get_parent
      ? (grub_gui_component_t) component->ops->get_parent (component)
      : 0;
  while (p)
    {
      grub_video_rect_t pb;
      if (p->ops && p->ops->get_bounds)
        {
          p->ops->get_bounds (p, &pb);
          bounds->x += pb.x;
          bounds->y += pb.y;
        }
      p = (p->ops && p->ops->get_parent)
          ? (grub_gui_component_t) p->ops->get_parent (p)
          : 0;
    }
}

static void
redraw_menu_visit (grub_gui_component_t component,
                   void *userdata)
{
  grub_gfxmenu_view_t view;
  const char *cid;
  view = userdata;
  cid = component->ops->get_id ? component->ops->get_id (component) : 0;
  if (component->ops->is_instance (component, "list")
      || (cid && grub_strncmp (cid, "VTOY_MENU_TIP_", 14) == 0))
    {
      grub_video_rect_t bounds;

      grubui_get_screen_bounds (component, &bounds);
      if (cid && grub_strncmp (cid, "VTOY_MENU_TIP_", 14) == 0)
        {
          unsigned max_w = (view->screen.width * 56) / 100;
          if (bounds.x < 0)
            bounds.x = 0;
          if (bounds.y < 0)
            bounds.y = 0;
          if ((unsigned) bounds.x < max_w && bounds.x + bounds.width > (int) max_w)
            bounds.width = max_w - bounds.x;
          if (bounds.y + bounds.height > (int) view->screen.height)
            bounds.height = view->screen.height - bounds.y;
        }
      grub_video_set_area_status (GRUB_VIDEO_AREA_ENABLED);
      grub_gfxmenu_view_redraw (view, &bounds);
    }
}

extern int g_menu_update_mode;

void
grub_gfxmenu_redraw_menu (grub_gfxmenu_view_t view)
{
  update_menu_components (view);

  grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                redraw_menu_visit, view);
  redraw_grubui_preview (view);

  grub_video_swap_buffers ();
  if (view->double_repaint)
    {
      grub_gui_iterate_recursively ((grub_gui_component_t) view->canvas,
                                    redraw_menu_visit, view);
      redraw_grubui_preview (view);
    }
}


void 
grub_gfxmenu_set_chosen_entry (int entry, void *data)
{
  grub_gfxmenu_view_t view = data;

  view->selected = entry;
  grub_gfxmenu_redraw_menu (view);

  
}

void
grub_gfxmenu_scroll_chosen_entry (void *data, int diren)
{
  grub_gfxmenu_view_t view = data;
  const char *item_title;
  int off;
  int max;

  if (!view->menu->size)
    return;

  item_title = grub_menu_get_entry (view->menu, view->selected)->title;
  off = view->menu_title_offset[view->selected] + diren;
  max = grub_utf8_get_num_code (item_title, grub_strlen(item_title));

  if (diren == 1000000)
    off = (max >= 20) ? (max - 20) : 0;
  else if (off < 0)
    off = 0;
  else if (off > max)
    off = max;

  view->menu_title_offset[view->selected] = off;
  grub_gfxmenu_redraw_menu (view);
}

static void
grub_gfxmenu_draw_terminal_box (void)
{
  grub_gfxmenu_box_t term_box;

  term_box = term_view->terminal_box;
  if (!term_box)
    return;

  grub_video_set_area_status (GRUB_VIDEO_AREA_DISABLED);

  term_box->set_content_size (term_box, term_view->terminal_rect.width,
			      term_view->terminal_rect.height);
  
  term_box->draw (term_box,
		  term_view->terminal_rect.x - term_box->get_left_pad (term_box),
		  term_view->terminal_rect.y - term_box->get_top_pad (term_box));
}

static void
get_min_terminal (grub_font_t terminal_font,
                  unsigned int border_width,
                  unsigned int *min_terminal_width,
                  unsigned int *min_terminal_height)
{
  struct grub_font_glyph *glyph;
  glyph = grub_font_get_glyph (terminal_font, 'M');
  *min_terminal_width = (glyph? glyph->device_width : 8) * 80
                        + 2 * border_width;
  *min_terminal_height = grub_font_get_max_char_height (terminal_font) * 24
                         + 2 * border_width;
}

static void
terminal_sanity_check (grub_gfxmenu_view_t view)
{
  if (!view->need_to_check_sanity)
    return;

  /* terminal_font was checked before in the init_terminal function. */
  grub_font_t terminal_font = grub_font_get (view->terminal_font_name);

  /* Non-negative numbers below. */
  int scr_x = view->screen.x;
  int scr_y = view->screen.y;
  int scr_width = view->screen.width;
  int scr_height = view->screen.height;
  int term_x = view->terminal_rect.x;
  int term_y = view->terminal_rect.y;
  int term_width = view->terminal_rect.width;
  int term_height = view->terminal_rect.height;

  /* Check that border_width isn't too big. */
  unsigned int border_width = view->terminal_border;
  unsigned int min_terminal_width;
  unsigned int min_terminal_height;
  get_min_terminal (terminal_font, border_width,
                    &min_terminal_width, &min_terminal_height);
  if (border_width > 3 && ((int) min_terminal_width >= scr_width
                           || (int) min_terminal_height >= scr_height))
    {
      border_width = 3;
      get_min_terminal (terminal_font, border_width,
                        &min_terminal_width, &min_terminal_height);
    }

  /* Sanity checks. */
  if (term_width > scr_width)
    term_width = scr_width;
  if (term_height > scr_height)
    term_height = scr_height;

  if (scr_width <= (int) min_terminal_width
      || scr_height <= (int) min_terminal_height)
    {
      /* The screen resulution is too low. Use all space, except a small border
         to show the user, that it is a window. Then center the window. */
      term_width = scr_width - 6 * border_width;
      term_height = scr_height - 6 * border_width;
      term_x = scr_x + (scr_width - term_width) / 2;
      term_y = scr_y + (scr_height - term_height) / 2;
    }
  else if (term_width < (int) min_terminal_width
           || term_height < (int) min_terminal_height)
    {
      /* The screen resolution is big enough. Make sure, that terminal screen
         dimensions aren't less than minimal values. Then center the window. */
      term_width = (int) min_terminal_width;
      term_height = (int) min_terminal_height;
      term_x = scr_x + (scr_width - term_width) / 2;
      term_y = scr_y + (scr_height - term_height) / 2;
    }

  /* At this point w and h are satisfying. */
  if (term_x + term_width > scr_width)
    term_x = scr_width - term_width;
  if (term_y + term_height > scr_height)
    term_y = scr_height - term_height;

  /* Write down corrected data. */
  view->terminal_rect.x = (unsigned int) term_x;
  view->terminal_rect.y = (unsigned int) term_y;
  view->terminal_rect.width = (unsigned int) term_width;
  view->terminal_rect.height = (unsigned int) term_height;
  view->terminal_border = border_width;

  view->need_to_check_sanity = 0;
}

static void
init_terminal (grub_gfxmenu_view_t view)
{
  grub_font_t terminal_font;

  terminal_font = grub_font_get (view->terminal_font_name);
  if (!terminal_font)
    {
      grub_error (GRUB_ERR_BAD_FONT, "no font loaded");
      return;
    }

  /* Check that terminal window size and position are sane. */
  terminal_sanity_check (view);

  term_view = view;

  /* Note: currently there is no API for changing the gfxterm font
     on the fly, so whatever font the initially loaded theme specifies
     will be permanent.  */
  grub_gfxterm_set_window (GRUB_VIDEO_RENDER_TARGET_DISPLAY,
                           view->terminal_rect.x,
                           view->terminal_rect.y,
                           view->terminal_rect.width,
                           view->terminal_rect.height,
                           view->double_repaint,
                           terminal_font,
                           view->terminal_border);
  grub_gfxterm_decorator_hook = grub_gfxmenu_draw_terminal_box;
}

static void
init_background (grub_gfxmenu_view_t view)
{
  if (view->scaled_desktop_image)
    return;

  if (s_cached_bg_bitmap && view->theme_path && s_cached_bg_theme
      && grub_strcmp (view->theme_path, s_cached_bg_theme) == 0
      && (int) view->screen.width == s_cached_bg_w
      && (int) view->screen.height == s_cached_bg_h)
    {
      view->scaled_desktop_image = s_cached_bg_bitmap;
      return;
    }

  if (!view->raw_desktop_image)
    return;

  struct grub_video_bitmap *scaled_bitmap;
  if (view->desktop_image_scale_method ==
      GRUB_VIDEO_BITMAP_SELECTION_METHOD_STRETCH)
    grub_video_bitmap_create_scaled (&scaled_bitmap,
                                     view->screen.width,
                                     view->screen.height,
                                     view->raw_desktop_image,
                                     GRUB_VIDEO_BITMAP_SCALE_METHOD_BEST);
  else
    grub_video_bitmap_scale_proportional (&scaled_bitmap,
                                          view->screen.width,
                                          view->screen.height,
                                          view->raw_desktop_image,
                                          GRUB_VIDEO_BITMAP_SCALE_METHOD_BEST,
                                          view->desktop_image_scale_method,
                                          view->desktop_image_v_align,
                                          view->desktop_image_h_align);
  if (! scaled_bitmap)
    return;

  if (s_cached_bg_bitmap)
    grub_video_bitmap_destroy (s_cached_bg_bitmap);
  grub_free (s_cached_bg_theme);
  s_cached_bg_bitmap = scaled_bitmap;
  s_cached_bg_theme = view->theme_path ? grub_strdup (view->theme_path) : 0;
  s_cached_bg_w = (int) view->screen.width;
  s_cached_bg_h = (int) view->screen.height;
  view->scaled_desktop_image = scaled_bitmap;
}

/* FIXME: previously notifications were displayed in special case.
   Is it necessary?
 */
#if 0
/* Sets MESSAGE as the progress message for the view.
   MESSAGE can be 0, in which case no message is displayed.  */
static void
set_progress_message (grub_gfxmenu_view_t view, const char *message)
{
  grub_free (view->progress_message_text);
  if (message)
    view->progress_message_text = grub_strdup (message);
  else
    view->progress_message_text = 0;
}

static void
notify_booting (grub_menu_entry_t entry, void *userdata)
{
  grub_gfxmenu_view_t view = (grub_gfxmenu_view_t) userdata;

  char *s = grub_malloc (100 + grub_strlen (entry->title));
  if (!s)
    return;

  grub_sprintf (s, "Booting '%s'", entry->title);
  set_progress_message (view, s);
  grub_free (s);
  grub_gfxmenu_view_redraw (view, &view->progress_message_frame);
  grub_video_swap_buffers ();
  if (view->double_repaint)
    grub_gfxmenu_view_redraw (view, &view->progress_message_frame);
}

static void
notify_fallback (grub_menu_entry_t entry, void *userdata)
{
  grub_gfxmenu_view_t view = (grub_gfxmenu_view_t) userdata;

  char *s = grub_malloc (100 + grub_strlen (entry->title));
  if (!s)
    return;

  grub_sprintf (s, "Falling back to '%s'", entry->title);
  set_progress_message (view, s);
  grub_free (s);
  grub_gfxmenu_view_redraw (view, &view->progress_message_frame);
  grub_video_swap_buffers ();
  if (view->double_repaint)
    grub_gfxmenu_view_redraw (view, &view->progress_message_frame);
}

static void
notify_execution_failure (void *userdata __attribute__ ((unused)))
{
}


static struct grub_menu_execute_callback execute_callback =
{
  .notify_booting = notify_booting,
  .notify_fallback = notify_fallback,
  .notify_failure = notify_execution_failure
};

#endif
