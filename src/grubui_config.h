/* GrubUi-Boots — Live Runtime Configuration Parser (grubui.conf) */
#ifndef GRUBUI_CONFIG_H
#define GRUBUI_CONFIG_H

#include <grub/types.h>
#include <grub/misc.h>
#include <grub/mm.h>
#include <grub/file.h>
#include <grub/err.h>

typedef struct grubui_rgb
{
  grub_uint8_t r;
  grub_uint8_t g;
  grub_uint8_t b;
} grubui_rgb_t;

struct grubui_config
{
  /* [general] */
  char title_text[128];
  int show_footer_hints;
  int show_menu_tips;
  int show_timeout;

  /* [colors] */
  grubui_rgb_t accent_color;
  grubui_rgb_t selection_color;
  grubui_rgb_t selection_border_color;
  grubui_rgb_t title_color;
  grubui_rgb_t item_color;
  grubui_rgb_t selected_item_color;
  grubui_rgb_t tip_color;
  grubui_rgb_t card_bg_color;
  int card_bg_alpha;
  int card_border_radius;
  grubui_rgb_t background_color;

  /* [preview_card] */
  int preview_enabled;
  int preview_show_title;
  int preview_max_title_chars;
  int preview_icon_size;
  int preview_card_width;
  int preview_card_height;

  /* [diagonal_wallpaper] */
  int diag_enabled;
  grubui_rgb_t diag_line_color;
  int diag_line_width;
  int diag_line_glow;
  int diag_vignette_strength;
  int diag_cache_slots;
  char diag_default_wallpaper[64];

  /* [stickman] */
  int stick_enabled;
  int stick_fps;
  int stick_speed_percent;
  grubui_rgb_t stick_body_color;
  grubui_rgb_t stick_head_color;
  grubui_rgb_t stick_scarf_color;
  grubui_rgb_t stick_saber_core_color;
  grubui_rgb_t stick_saber_glow_color;
  grubui_rgb_t stick_beam_color;
  grubui_rgb_t stick_spark_color;

  int loaded;
};

static struct grubui_config g_grubui_cfg;
static char s_cfg_loaded_path[256];

static inline grubui_rgb_t
grubui_rgb (grub_uint8_t r, grub_uint8_t g, grub_uint8_t b)
{
  grubui_rgb_t c;
  c.r = r;
  c.g = g;
  c.b = b;
  return c;
}

static void
grubui_config_set_defaults (struct grubui_config *cfg)
{
  grub_memset (cfg, 0, sizeof (*cfg));

  /* [general] */
  grub_strncpy (cfg->title_text, "GrubUi", sizeof (cfg->title_text) - 1);
  cfg->show_footer_hints = 1;
  cfg->show_menu_tips = 1;
  cfg->show_timeout = 1;

  /* [colors] */
  cfg->accent_color = grubui_rgb (56, 189, 248);
  cfg->selection_color = grubui_rgb (37, 99, 235);
  cfg->selection_border_color = grubui_rgb (96, 165, 250);
  cfg->title_color = grubui_rgb (248, 250, 252);
  cfg->item_color = grubui_rgb (148, 163, 184);
  cfg->selected_item_color = grubui_rgb (255, 255, 255);
  cfg->tip_color = grubui_rgb (226, 232, 240);
  cfg->card_bg_color = grubui_rgb (9, 16, 30);
  cfg->card_bg_alpha = 185;
  cfg->card_border_radius = 14;
  cfg->background_color = grubui_rgb (5, 10, 20);

  /* [preview_card] */
  cfg->preview_enabled = 1;
  cfg->preview_show_title = 1;
  cfg->preview_max_title_chars = 16;
  cfg->preview_icon_size = 128;
  cfg->preview_card_width = 248;
  cfg->preview_card_height = 216;

  /* [diagonal_wallpaper] */
  cfg->diag_enabled = 1;
  cfg->diag_line_color = grubui_rgb (56, 189, 248);
  cfg->diag_line_width = 3;
  cfg->diag_line_glow = 1;
  cfg->diag_vignette_strength = 35;
  cfg->diag_cache_slots = 32;
  grub_strncpy (cfg->diag_default_wallpaper, "default.jpg",
                sizeof (cfg->diag_default_wallpaper) - 1);

  /* [stickman] */
  cfg->stick_enabled = 1;
  cfg->stick_fps = 60;
  cfg->stick_speed_percent = 100;
  cfg->stick_body_color = grubui_rgb (248, 250, 252);
  cfg->stick_head_color = grubui_rgb (255, 255, 255);
  cfg->stick_scarf_color = grubui_rgb (56, 189, 248);
  cfg->stick_saber_core_color = grubui_rgb (224, 242, 254);
  cfg->stick_saber_glow_color = grubui_rgb (56, 189, 248);
  cfg->stick_beam_color = grubui_rgb (0, 229, 255);
  cfg->stick_spark_color = grubui_rgb (125, 211, 252);

  cfg->loaded = 1;
}

static int
grubui_hex_val (char c)
{
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return 10 + (c - 'a');
  if (c >= 'A' && c <= 'F')
    return 10 + (c - 'A');
  return -1;
}

static int
grubui_parse_hex_rgb (const char *s, grubui_rgb_t *out)
{
  int v[6];
  int i;
  if (! s)
    return 0;
  if (s[0] == '#')
    s++;
  if (grub_strlen (s) < 6)
    return 0;
  for (i = 0; i < 6; i++)
    {
      v[i] = grubui_hex_val (s[i]);
      if (v[i] < 0)
        return 0;
    }
  out->r = (grub_uint8_t) ((v[0] << 4) | v[1]);
  out->g = (grub_uint8_t) ((v[2] << 4) | v[3]);
  out->b = (grub_uint8_t) ((v[4] << 4) | v[5]);
  return 1;
}

static int
grubui_parse_int (const char *s, int min_v, int max_v, int def_v)
{
  long val = 0;
  int neg = 0;
  int has_digit = 0;
  if (! s || ! *s)
    return def_v;
  if (*s == '-')
    {
      neg = 1;
      s++;
    }
  while (*s >= '0' && *s <= '9')
    {
      val = val * 10 + (*s - '0');
      has_digit = 1;
      s++;
    }
  if (! has_digit)
    return def_v;
  if (neg)
    val = -val;
  if (val < min_v)
    return min_v;
  if (val > max_v)
    return max_v;
  return (int) val;
}

static char *
grubui_trim (char *s)
{
  grub_size_t len;
  while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')
    s++;
  len = grub_strlen (s);
  while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t'
                     || s[len - 1] == '\r' || s[len - 1] == '\n'))
    {
      s[len - 1] = '\0';
      len--;
    }
  return s;
}

static void
grubui_config_apply_kv (struct grubui_config *cfg, const char *sec,
                        const char *key, const char *val)
{
  if (! sec || ! key || ! val)
    return;

  if (grub_strcmp (sec, "general") == 0)
    {
      if (grub_strcmp (key, "title_text") == 0)
        {
          grub_strncpy (cfg->title_text, val, sizeof (cfg->title_text) - 1);
          cfg->title_text[sizeof (cfg->title_text) - 1] = '\0';
        }
      else if (grub_strcmp (key, "show_footer_hints") == 0)
        cfg->show_footer_hints = grubui_parse_int (val, 0, 1, 1);
      else if (grub_strcmp (key, "show_menu_tips") == 0)
        cfg->show_menu_tips = grubui_parse_int (val, 0, 1, 1);
      else if (grub_strcmp (key, "show_timeout") == 0)
        cfg->show_timeout = grubui_parse_int (val, 0, 1, 1);
    }
  else if (grub_strcmp (sec, "colors") == 0)
    {
      if (grub_strcmp (key, "accent_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->accent_color);
      else if (grub_strcmp (key, "selection_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->selection_color);
      else if (grub_strcmp (key, "selection_border_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->selection_border_color);
      else if (grub_strcmp (key, "title_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->title_color);
      else if (grub_strcmp (key, "item_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->item_color);
      else if (grub_strcmp (key, "selected_item_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->selected_item_color);
      else if (grub_strcmp (key, "tip_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->tip_color);
      else if (grub_strcmp (key, "card_bg_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->card_bg_color);
      else if (grub_strcmp (key, "card_bg_alpha") == 0)
        cfg->card_bg_alpha = grubui_parse_int (val, 0, 255, 185);
      else if (grub_strcmp (key, "card_border_radius") == 0)
        cfg->card_border_radius = grubui_parse_int (val, 0, 48, 14);
      else if (grub_strcmp (key, "background_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->background_color);
    }
  else if (grub_strcmp (sec, "preview_card") == 0)
    {
      if (grub_strcmp (key, "enabled") == 0)
        cfg->preview_enabled = grubui_parse_int (val, 0, 1, 1);
      else if (grub_strcmp (key, "show_title") == 0)
        cfg->preview_show_title = grubui_parse_int (val, 0, 1, 1);
      else if (grub_strcmp (key, "max_title_chars") == 0)
        cfg->preview_max_title_chars = grubui_parse_int (val, 4, 64, 16);
      else if (grub_strcmp (key, "icon_size") == 0)
        cfg->preview_icon_size = grubui_parse_int (val, 32, 256, 128);
      else if (grub_strcmp (key, "card_width") == 0)
        cfg->preview_card_width = grubui_parse_int (val, 160, 480, 248);
      else if (grub_strcmp (key, "card_height") == 0)
        cfg->preview_card_height = grubui_parse_int (val, 140, 480, 216);
    }
  else if (grub_strcmp (sec, "diagonal_wallpaper") == 0)
    {
      if (grub_strcmp (key, "enabled") == 0)
        cfg->diag_enabled = grubui_parse_int (val, 0, 1, 1);
      else if (grub_strcmp (key, "line_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->diag_line_color);
      else if (grub_strcmp (key, "line_width") == 0)
        cfg->diag_line_width = grubui_parse_int (val, 0, 12, 3);
      else if (grub_strcmp (key, "line_glow") == 0)
        cfg->diag_line_glow = grubui_parse_int (val, 0, 1, 1);
      else if (grub_strcmp (key, "vignette_strength") == 0)
        cfg->diag_vignette_strength = grubui_parse_int (val, 0, 100, 35);
      else if (grub_strcmp (key, "cache_slots") == 0)
        cfg->diag_cache_slots = grubui_parse_int (val, 1, 12, 6);
      else if (grub_strcmp (key, "default_wallpaper") == 0)
        {
          grub_strncpy (cfg->diag_default_wallpaper, val,
                        sizeof (cfg->diag_default_wallpaper) - 1);
          cfg->diag_default_wallpaper[sizeof (cfg->diag_default_wallpaper) - 1] = '\0';
        }
    }
  else if (grub_strcmp (sec, "stickman") == 0)
    {
      if (grub_strcmp (key, "enabled") == 0)
        cfg->stick_enabled = grubui_parse_int (val, 0, 1, 1);
      else if (grub_strcmp (key, "fps") == 0)
        cfg->stick_fps = grubui_parse_int (val, 10, 120, 60);
      else if (grub_strcmp (key, "speed_percent") == 0)
        cfg->stick_speed_percent = grubui_parse_int (val, 25, 250, 100);
      else if (grub_strcmp (key, "body_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->stick_body_color);
      else if (grub_strcmp (key, "head_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->stick_head_color);
      else if (grub_strcmp (key, "scarf_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->stick_scarf_color);
      else if (grub_strcmp (key, "saber_core_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->stick_saber_core_color);
      else if (grub_strcmp (key, "saber_glow_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->stick_saber_glow_color);
      else if (grub_strcmp (key, "beam_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->stick_beam_color);
      else if (grub_strcmp (key, "spark_color") == 0)
        grubui_parse_hex_rgb (val, &cfg->stick_spark_color);
    }
}

static void
grubui_config_load (const char *theme_path)
{
  char theme_dir[256];
  char conf_path[320];
  char *slash;
  grub_file_t file;
  grub_off_t fsize;
  char *buf;
  grub_ssize_t nread;
  char cur_sec[64];
  char *p;

  if (! g_grubui_cfg.loaded)
    grubui_config_set_defaults (&g_grubui_cfg);

  if (! theme_path || ! theme_path[0])
    return;

  if (s_cfg_loaded_path[0] && grub_strcmp (s_cfg_loaded_path, theme_path) == 0)
    return;

  grubui_config_set_defaults (&g_grubui_cfg);
  grub_strncpy (s_cfg_loaded_path, theme_path, sizeof (s_cfg_loaded_path) - 1);
  s_cfg_loaded_path[sizeof (s_cfg_loaded_path) - 1] = '\0';

  grub_strncpy (theme_dir, theme_path, sizeof (theme_dir) - 1);
  theme_dir[sizeof (theme_dir) - 1] = '\0';
  slash = grub_strrchr (theme_dir, '/');
  if (slash)
    *slash = '\0';

  grub_snprintf (conf_path, sizeof (conf_path), "%s/grubui.conf", theme_dir);
  file = grub_file_open (conf_path, GRUB_FILE_TYPE_CONFIG);
  if (! file)
    {
      grub_errno = GRUB_ERR_NONE;
      return;
    }

  fsize = grub_file_size (file);
  if (fsize == 0 || fsize > 65536)
    {
      grub_file_close (file);
      grub_errno = GRUB_ERR_NONE;
      return;
    }

  buf = grub_malloc ((grub_size_t) fsize + 1);
  if (! buf)
    {
      grub_file_close (file);
      grub_errno = GRUB_ERR_NONE;
      return;
    }

  nread = grub_file_read (file, buf, (grub_size_t) fsize);
  grub_file_close (file);
  grub_errno = GRUB_ERR_NONE;
  if (nread <= 0)
    {
      grub_free (buf);
      return;
    }
  buf[nread] = '\0';

  cur_sec[0] = '\0';
  p = buf;
  while (*p)
    {
      char *eol = grub_strchr (p, '\n');
      char *line;
      if (eol)
        *eol = '\0';

      line = grubui_trim (p);
      if (line[0] && line[0] != '#' && line[0] != ';')
        {
          grub_size_t llen = grub_strlen (line);
          if (line[0] == '[' && line[llen - 1] == ']')
            {
              line[llen - 1] = '\0';
              grub_strncpy (cur_sec, grubui_trim (line + 1), sizeof (cur_sec) - 1);
              cur_sec[sizeof (cur_sec) - 1] = '\0';
            }
          else
            {
              char *eq = grub_strchr (line, '=');
              if (eq)
                {
                  char *k;
                  char *v;
                  grub_size_t vlen;
                  *eq = '\0';
                  k = grubui_trim (line);
                  v = grubui_trim (eq + 1);
                  vlen = grub_strlen (v);
                  if (vlen >= 2 && ((v[0] == '"' && v[vlen - 1] == '"')
                                    || (v[0] == '\'' && v[vlen - 1] == '\'')))
                    {
                      v[vlen - 1] = '\0';
                      v++;
                    }
                  grubui_config_apply_kv (&g_grubui_cfg, cur_sec, k, v);
                }
            }
        }

      if (! eol)
        break;
      p = eol + 1;
    }

  grub_free (buf);
}

#endif /* GRUBUI_CONFIG_H */
