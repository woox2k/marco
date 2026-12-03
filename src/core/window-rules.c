/* Persistent settings for the first managed window with a given X11 identity. */

#include <config.h>
#include <errno.h>
#include <gio/gio.h>
#include <glib/gi18n-lib.h>

#include "window-rules.h"
#include "workspace.h"
#include "util.h"

#ifdef HAVE_RANDR
#include <X11/extensions/Xrandr.h>
#endif

static const struct
{
  MetaMenuOp flag;
  const char *key;
} rule_options[] = {
  { META_MENU_OP_RULE_SIZE, "remember-size" },
  { META_MENU_OP_RULE_POSITION, "remember-position-and-monitor" },
  { META_MENU_OP_RULE_WORKSPACE, "remember-workspace" },
  { META_MENU_OP_RULE_MAXIMIZED, "open-maximized" },
  { META_MENU_OP_RULE_BORDERLESS, "hide-decorations" }
};

static gboolean
load_rules (GKeyFile *rules, const char *path)
{
  g_autoptr(GError) error = NULL;

  if (g_key_file_load_from_file (rules, path, G_KEY_FILE_KEEP_COMMENTS, &error) ||
      g_error_matches (error, G_FILE_ERROR, G_FILE_ERROR_NOENT))
    return TRUE;

  meta_warning ("Cannot read window settings from %s: %s\n", path, error->message);
  return FALSE;
}

/* Match outputs by connector name when RandR exposes a CRTC with the
 * Xinerama monitor's geometry. Mirrored outputs share one monitor. */
static char *
monitor_id (MetaWindow *window, const MetaXineramaScreenInfo *monitor)
{
#ifdef HAVE_RANDR
  Display *display = window->display->xdisplay;
  XRRScreenResources *resources;
  int event_base, error_base;
  char *name = NULL;

  if (XRRQueryExtension (display, &event_base, &error_base))
    {
      resources = XRRGetScreenResourcesCurrent (display, window->screen->xroot);
      if (resources)
        {
          for (int i = 0; i < resources->noutput && !name; i++)
            {
              XRROutputInfo *output =
                XRRGetOutputInfo (display, resources, resources->outputs[i]);
              if (output && output->crtc)
                {
                  XRRCrtcInfo *crtc = XRRGetCrtcInfo (display, resources, output->crtc);
                  if (crtc && crtc->x == monitor->rect.x && crtc->y == monitor->rect.y &&
                      crtc->width == (unsigned) monitor->rect.width &&
                      crtc->height == (unsigned) monitor->rect.height)
                    name = g_strndup (output->name, output->nameLen);
                  if (crtc)
                    XRRFreeCrtcInfo (crtc);
                }
              if (output)
                XRRFreeOutputInfo (output);
            }
          XRRFreeScreenResources (resources);
        }
    }
  if (name)
    return name;
#endif
  return g_strdup_printf ("xinerama:%d", monitor->number);
}

static char *
rules_path (void)
{
  return g_build_filename (g_get_user_config_dir (), "marco", "window-rules.ini", NULL);
}

static void
config_folder_opened (GObject *source, GAsyncResult *result, gpointer data)
{
  g_autoptr(GError) error = NULL;

  if (!g_app_info_launch_default_for_uri_finish (result, &error))
    meta_warning (_("Cannot open window settings folder: %s\n"), error->message);
}

void
meta_window_rules_open_config (void)
{
  g_autofree char *path = rules_path ();
  g_autofree char *dir = g_path_get_dirname (path);
  g_autoptr(GFile) folder = g_file_new_for_path (dir);
  g_autofree char *uri = g_file_get_uri (folder);

  if (g_mkdir_with_parents (dir, 0700) < 0)
    {
      meta_warning (_("Cannot create window settings folder %s: %s\n"),
                    dir, g_strerror (errno));
      return;
    }

  g_app_info_launch_default_for_uri_async (uri, NULL, NULL, config_folder_opened, NULL);
}

static char *
title_key (MetaWindow *window)
{
  if (!window->rules_base_key || !window->rules_title || !*window->rules_title)
    return NULL;

  g_autofree char *title = g_uri_escape_string (window->rules_title, NULL, FALSE);
  return g_strconcat (window->rules_base_key, "|title=", title, NULL);
}

static gboolean
profile_has_window (MetaWindow *window, gboolean primary_only)
{
  g_autoptr(GSList) windows = meta_display_list_windows (window->display);
  for (GSList *l = windows; l; l = l->next)
    {
      MetaWindow *other = l->data;
      if (other != window && other->screen == window->screen &&
          (!primary_only || other->rules_primary) &&
          g_strcmp0 (window->rules_key, other->rules_key) == 0)
        return TRUE;
    }
  return FALSE;
}

static MetaMenuOp
profile_flags (MetaWindow *window, GKeyFile *rules)
{
  MetaMenuOp flags = META_MENU_OP_NONE;
  for (guint i = 0; i < G_N_ELEMENTS (rule_options); i++)
    if (g_key_file_get_boolean (rules, window->rules_key, rule_options[i].key, NULL))
      flags |= rule_options[i].flag;
  return flags;
}

static gboolean
profile_applies_to_all (MetaWindow *window, GKeyFile *rules)
{
  return g_key_file_get_boolean (rules, window->rules_key, "apply-to-all", NULL);
}

static gboolean
profile_sticky (MetaWindow *window, GKeyFile *rules)
{
  return g_key_file_get_boolean (rules, window->rules_key, "always-on-visible-workspace", NULL);
}

void
meta_window_rules_load (MetaWindow *window)
{
  g_autofree char *instance = NULL;
  g_autofree char *app_class = NULL;
  g_autofree char *role = NULL;
  g_autofree char *path = NULL;
  g_autoptr(GKeyFile) rules = NULL;
  g_autofree char *exact_key = NULL;
  const char *type;

  switch (window->type)
    {
    case META_WINDOW_NORMAL: type = "normal"; break;
    case META_WINDOW_DIALOG: type = "dialog"; break;
    case META_WINDOW_MODAL_DIALOG: type = "modal"; break;
    default: return;
    }

  if (!window->res_name || !*window->res_name ||
      !window->res_class || !*window->res_class)
    return;

  instance = g_uri_escape_string (window->res_name, NULL, FALSE);
  app_class = g_uri_escape_string (window->res_class, NULL, FALSE);
  role = g_uri_escape_string (window->role ? window->role : "", NULL, FALSE);
  window->rules_base_key = g_strdup_printf ("%s|%s|%s|%s", instance, app_class, role, type);
  window->rules_key = g_strdup (window->rules_base_key);
  window->rules_workspace = -1;
  path = rules_path ();
  rules = g_key_file_new ();
  if (!load_rules (rules, path))
    return;

  exact_key = title_key (window);
  if (exact_key && g_key_file_has_group (rules, exact_key))
    {
      g_free (window->rules_key);
      window->rules_key = g_steal_pointer (&exact_key);
    }

  gboolean all = profile_applies_to_all (window, rules);
  window->rules_primary = !profile_has_window (window, FALSE);
  if (!window->rules_primary && !all)
    return;

  window->rules_save_on_close = !all;
  window->rules_sticky = profile_sticky (window, rules);
  window->rules_flags = profile_flags (window, rules);

  if (window->rules_flags & META_MENU_OP_RULE_SIZE)
    {
      window->rules_rect.width = g_key_file_get_integer (rules, window->rules_key, "width", NULL);
      window->rules_rect.height = g_key_file_get_integer (rules, window->rules_key, "height", NULL);
    }

  if (window->rules_flags & META_MENU_OP_RULE_POSITION)
    {
      window->rules_monitor = g_key_file_get_string (rules, window->rules_key, "monitor", NULL);
      window->rules_rect.x = g_key_file_get_integer (rules, window->rules_key, "x", NULL);
      window->rules_rect.y = g_key_file_get_integer (rules, window->rules_key, "y", NULL);
    }

  if (window->rules_flags & META_MENU_OP_RULE_WORKSPACE)
    {
      g_autoptr(GError) error = NULL;
      int index = g_key_file_get_integer (rules, window->rules_key, "workspace", &error);
      if (!error && index >= 0)
        window->rules_workspace = index;
    }

  window->rules_geometry_pending =
    (window->rules_flags & (META_MENU_OP_RULE_SIZE | META_MENU_OP_RULE_POSITION)) != 0;
}

void
meta_window_rules_apply_geometry (MetaWindow *window, MetaRectangle *rect)
{
  if (!window->rules_geometry_pending)
    return;

  window->rules_geometry_pending = FALSE;
  if (window->rules_rect.width > 0 && window->rules_rect.height > 0)
    {
      rect->width = MIN (window->rules_rect.width, window->screen->rect.width);
      rect->height = MIN (window->rules_rect.height, window->screen->rect.height);
    }

  if (!window->rules_monitor)
    return;

  for (int i = 0; i < window->screen->n_xinerama_infos; i++)
    {
      const MetaXineramaScreenInfo *monitor = &window->screen->xinerama_infos[i];
      g_autofree char *id = monitor_id (window, monitor);
      if (g_strcmp0 (id, window->rules_monitor) == 0)
        {
          MetaRectangle area;
          meta_window_get_work_area_for_xinerama (window, monitor->number, &area);
          rect->x = area.x + CLAMP (window->rules_rect.x, 0, MAX (0, area.width - rect->width));
          rect->y = area.y + CLAMP (window->rules_rect.y, 0, MAX (0, area.height - rect->height));
          return;
        }
    }
  window->rules_monitor_missing = TRUE;
}

static void
write_rules (GKeyFile *rules, const char *path)
{
  g_autoptr(GError) error = NULL;
  g_autofree char *dir = g_path_get_dirname (path);
  if (g_mkdir_with_parents (dir, 0700) < 0)
    meta_warning ("Cannot create window settings directory %s\n", dir);
  else if (!g_key_file_save_to_file (rules, path, &error))
    meta_warning ("Cannot save window settings to %s: %s\n", path, error->message);
}

static void
save_rules (MetaWindow *window, GKeyFile *rules, const char *path)
{
  const char *key = window->rules_key;
  MetaRectangle current, normal;

  if (!window->rules_flags && !window->rules_sticky &&
      !profile_applies_to_all (window, rules) &&
      g_str_equal (key, window->rules_base_key))
    {
      if (g_key_file_remove_group (rules, key, NULL))
        write_rules (rules, path);
      return;
    }

  g_key_file_set_boolean (rules, key, "always-on-visible-workspace", window->rules_sticky);
  for (guint i = 0; i < G_N_ELEMENTS (rule_options); i++)
    g_key_file_set_boolean (rules, key, rule_options[i].key,
                            (window->rules_flags & rule_options[i].flag) != 0);

  meta_window_get_client_root_coords (window, &current);
  normal = current;
  if (window->fullscreen || window->maximized_horizontally ||
      window->maximized_vertically || META_WINDOW_TILED (window))
    normal = window->saved_rect;

  if ((window->rules_flags & META_MENU_OP_RULE_SIZE) && !window->rules_geometry_pending)
    {
      g_key_file_set_integer (rules, key, "width", normal.width);
      g_key_file_set_integer (rules, key, "height", normal.height);
    }

  if ((window->rules_flags & META_MENU_OP_RULE_POSITION) &&
      !window->rules_geometry_pending && !window->rules_monitor_missing)
    {
      MetaRectangle area, normal_area;
      const MetaXineramaScreenInfo *monitor =
        meta_screen_get_xinerama_for_rect (window->screen, &current);
      const MetaXineramaScreenInfo *normal_monitor =
        meta_screen_get_xinerama_for_rect (window->screen, &normal);
      g_autofree char *id = monitor_id (window, monitor);

      meta_window_get_work_area_for_xinerama (window, monitor->number, &area);
      meta_window_get_work_area_for_xinerama (window, normal_monitor->number, &normal_area);
      g_key_file_set_string (rules, key, "monitor", id);
      g_key_file_set_integer (rules, key, "x",
                              CLAMP (normal.x - normal_area.x, 0, MAX (0, area.width - normal.width)));
      g_key_file_set_integer (rules, key, "y",
                              CLAMP (normal.y - normal_area.y, 0, MAX (0, area.height - normal.height)));
    }

  if ((window->rules_flags & META_MENU_OP_RULE_WORKSPACE) && window->workspace &&
      !window->on_all_workspaces && !window->rules_workspace_missing)
    g_key_file_set_integer (rules, key, "workspace", meta_workspace_index (window->workspace));

  write_rules (rules, path);
}

MetaMenuOp
meta_window_rules_menu (MetaWindow *window, MetaMenuOp *insensitive)
{
  g_autofree char *path = rules_path ();
  g_autoptr(GKeyFile) rules = g_key_file_new ();
  MetaMenuOp checked;

  if (!window->rules_key || !load_rules (rules, path))
    {
      *insensitive |= META_MENU_OP_RULES | META_MENU_OP_RULE_IDENTITY |
                      META_MENU_OP_RULE_TITLE | META_MENU_OP_RULE_FIRST |
                      META_MENU_OP_RULE_ALL | META_MENU_OP_RULE_CLAIM;
      return META_MENU_OP_NONE;
    }

  gboolean all = profile_applies_to_all (window, rules);
  if (!window->rules_primary && !all)
    *insensitive |= META_MENU_OP_RULES;
  if (window->rules_primary || all || profile_has_window (window, TRUE))
    *insensitive |= META_MENU_OP_RULE_CLAIM;
  if (!window->rules_title || !*window->rules_title)
    *insensitive |= META_MENU_OP_RULE_TITLE;

  checked = profile_flags (window, rules);
  if (profile_sticky (window, rules))
    checked |= META_MENU_OP_STICK;
  checked |= all ? META_MENU_OP_RULE_ALL : META_MENU_OP_RULE_FIRST;
  checked |= g_str_equal (window->rules_key, window->rules_base_key)
    ? META_MENU_OP_RULE_IDENTITY : META_MENU_OP_RULE_TITLE;
  if (!g_key_file_has_group (rules, window->rules_key))
    *insensitive |= META_MENU_OP_RULE_FORGET;
  return checked;
}

void
meta_window_rules_save (MetaWindow *window)
{
  if (!window->rules_primary || !window->rules_save_on_close)
    return;

  g_autofree char *path = rules_path ();
  g_autoptr(GKeyFile) rules = g_key_file_new ();
  if (!load_rules (rules, path) || profile_applies_to_all (window, rules) ||
      !g_key_file_has_group (rules, window->rules_key))
    return;

  /* Another matching window may have edited the profile while it was
   * shared. Save placement using the current options, not this window's
   * snapshot from when it was mapped. */
  window->rules_flags = profile_flags (window, rules);
  window->rules_sticky = profile_sticky (window, rules);

  if (window->rules_sticky || (window->rules_flags & META_MENU_OP_RULE_WORKSPACE))
    window->rules_sticky = window->on_all_workspaces;

  save_rules (window, rules, path);
}

void
meta_window_rules_set_sticky (MetaWindow *window)
{
  if (!window->rules_key || window->always_sticky)
    return;

  g_autofree char *path = rules_path ();
  g_autoptr(GKeyFile) rules = g_key_file_new ();
  if (!load_rules (rules, path) ||
      (!window->rules_primary && !profile_applies_to_all (window, rules)) ||
      profile_sticky (window, rules) == window->on_all_workspaces)
    return;

  window->rules_flags = profile_flags (window, rules);
  window->rules_sticky = window->on_all_workspaces;
  window->rules_save_on_close = TRUE;
  save_rules (window, rules, path);
}

static void
select_profile (MetaWindow *window, GKeyFile *rules, const char *path,
                MetaMenuOp op)
{
  g_autofree char *key = op == META_MENU_OP_RULE_TITLE
    ? title_key (window) : g_strdup (window->rules_base_key);

  if (!key || g_str_equal (key, window->rules_key))
    return;

  g_free (window->rules_key);
  window->rules_key = g_steal_pointer (&key);
  window->rules_save_on_close = FALSE;
  window->rules_geometry_pending = FALSE;
  window->rules_primary = !profile_has_window (window, TRUE);
  if (op == META_MENU_OP_RULE_TITLE && !g_key_file_has_group (rules, window->rules_key))
    {
      g_key_file_set_boolean (rules, window->rules_key, "apply-to-all", FALSE);
      write_rules (rules, path);
    }
}

void
meta_window_rules_toggle (MetaWindow *window, MetaMenuOp op)
{
  if (!window->rules_key)
    return;

  g_autofree char *path = rules_path ();
  g_autoptr(GKeyFile) rules = g_key_file_new ();
  if (!load_rules (rules, path))
    return;

  if (op == META_MENU_OP_RULE_IDENTITY || op == META_MENU_OP_RULE_TITLE)
    {
      select_profile (window, rules, path, op);
      return;
    }

  if (op == META_MENU_OP_RULE_CLAIM)
    {
      if (!profile_has_window (window, TRUE))
        window->rules_primary = TRUE;
      return;
    }

  gboolean all = profile_applies_to_all (window, rules);
  if (op == META_MENU_OP_RULE_FIRST || op == META_MENU_OP_RULE_ALL)
    {
      if (all != (op == META_MENU_OP_RULE_ALL))
        {
          if (op == META_MENU_OP_RULE_FIRST && !window->rules_primary &&
              !profile_has_window (window, TRUE))
            window->rules_primary = TRUE;

          g_key_file_set_boolean (rules, window->rules_key, "apply-to-all",
                                  op == META_MENU_OP_RULE_ALL);
          write_rules (rules, path);
        }
      return;
    }

  if (!window->rules_primary && !all)
    return;

  if (op == META_MENU_OP_RULE_FORGET)
    {
      window->rules_flags = 0;
      window->rules_sticky = FALSE;
      window->rules_geometry_pending = FALSE;
      if (g_key_file_remove_group (rules, window->rules_key, NULL))
        write_rules (rules, path);
      return;
    }

  window->rules_flags = profile_flags (window, rules);
  window->rules_sticky = profile_sticky (window, rules);
  if (op != META_MENU_OP_RULE_SAVE)
    window->rules_flags ^= op;
  window->rules_save_on_close = TRUE;
  if (op == META_MENU_OP_RULE_SAVE)
    window->rules_geometry_pending = FALSE;
  if (op == META_MENU_OP_RULE_POSITION || op == META_MENU_OP_RULE_SAVE)
    window->rules_monitor_missing = FALSE;
  if (op == META_MENU_OP_RULE_WORKSPACE || op == META_MENU_OP_RULE_SAVE)
    {
      window->rules_workspace_missing = FALSE;
      if (window->rules_flags & META_MENU_OP_RULE_WORKSPACE)
        window->rules_sticky = window->on_all_workspaces;
    }
  save_rules (window, rules, path);
}
