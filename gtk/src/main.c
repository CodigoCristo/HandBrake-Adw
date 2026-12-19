/* main.c
 *
 * Copyright (C) 2008-2026 John Stebbins <stebbins@stebbins>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2,
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "application.h"
#include "settings.h"
#include "ui_res.h"

#include <locale.h>

/*
 * Install prefix: the parent of bin/ (Linux, macOS, installed Windows layout).
 * On Windows GLib also handles the portable layout, where the executable sits
 * at the top of the folder next to share/ and lib/.
 */
static char *
get_prefix (const char *app_dir)
{
#if defined(_WIN32)
    char *prefix = g_win32_get_package_installation_directory_of_module(NULL);
    if (prefix != NULL)
        return prefix;
#endif
    return g_path_get_dirname(app_dir);
}

static char *
get_locale_dir (const char *app_dir)
{
    g_autofree char *prefix = get_prefix(app_dir);
    char *dir = g_canonicalize_filename(PACKAGE_LOCALE_DIR, prefix);
    if (g_file_test(dir, G_FILE_TEST_IS_DIR))
        return dir;

    // HandBrake-Adw: when run from the build tree (build/gtk/src/ghb-adw)
    // the compiled catalogs live in build/gtk/po/<lang>/LC_MESSAGES.
    g_autofree char *build_po = g_build_filename(prefix, "po", NULL);
    if (g_file_test(build_po, G_FILE_TEST_IS_DIR))
    {
        g_free(dir);
        return g_steal_pointer(&build_po);
    }
    return dir;
}

static char *
get_app_dir (const char *app_cmd)
{
    // The preferred method, only works on Linux and certain other OSes
    g_autofree char *link = g_file_read_link("/proc/self/exe", NULL);
    if (link != NULL)
        return g_path_get_dirname(link);

    // Alternatively, work out the path from the command name, path and cwd
    if (g_path_is_absolute(app_cmd))
        return g_path_get_dirname(app_cmd);

    g_autofree char *path_cmd = g_find_program_in_path(app_cmd);
    if (path_cmd != NULL)
        return g_path_get_dirname(path_cmd);

    g_autofree char *cwd = g_get_current_dir();
    g_autofree char *cmd_dir = g_path_get_dirname(app_cmd);
    return g_canonicalize_filename(app_cmd, cwd);
}

int
main (int argc, char *argv[])
{
    setlocale(LC_ALL, "");

#if !defined(_WIN32)
    // HandBrake-Adw: use GTK's OpenGL renderer on Linux and macOS. The Vulkan
    // renderer has crashed with NVIDIA drivers; GSK_RENDERER still overrides.
    // On Windows GTK's GL renderer needs DirectComposition, so GTK chooses.
    g_setenv("GSK_RENDERER", "gl", FALSE);
#endif

    g_autofree char *app_dir = get_app_dir(argv ? argv[0] : NULL);
#if defined(_WIN32)
    // Tell gdk-pixbuf where its loader cache is: next to the executable
    // (upstream layout) or in <prefix>/lib (HandBrake-Adw bundle layout).
    {
        g_autofree char *prefix = get_prefix(app_dir);
        g_autofree char *local = g_build_filename(app_dir, "ghb.exe.local",
                                                  "loaders.cache", NULL);
        g_autofree char *bundled = g_build_filename(prefix, "lib", "gdk-pixbuf-2.0",
                                                    "2.10.0", "loaders.cache", NULL);
        if (g_file_test(local, G_FILE_TEST_EXISTS))
            g_setenv("GDK_PIXBUF_MODULE_FILE", local, TRUE);
        else if (g_file_test(bundled, G_FILE_TEST_EXISTS))
            g_setenv("GDK_PIXBUF_MODULE_FILE", bundled, TRUE);

        // GStreamer (built-in player) looks for its plugins relative to a
        // bin\ folder; in the portable layout the DLLs sit next to the
        // program, so tell it where the bundled plugins and scanner are.
        g_autofree char *gst_plugins = g_build_filename(prefix, "lib",
                                                        "gstreamer-1.0", NULL);
        // The scanner sits next to the DLLs it needs (Windows looks for a
        // program's DLLs in the program's own folder).
        g_autofree char *gst_scanner = g_build_filename(prefix,
                                                "gst-plugin-scanner.exe", NULL);
        if (g_file_test(gst_plugins, G_FILE_TEST_IS_DIR))
        {
            g_setenv("GST_PLUGIN_SYSTEM_PATH_1_0", gst_plugins, FALSE);
            g_setenv("GST_PLUGIN_PATH_1_0", "", FALSE);
            g_autofree char *registry = g_build_filename(g_get_user_cache_dir(),
                            "HandBrake-Adw", "gstreamer-registry.bin", NULL);
            g_setenv("GST_REGISTRY_1_0", registry, FALSE);
        }
        if (g_file_test(gst_scanner, G_FILE_TEST_EXISTS))
            g_setenv("GST_PLUGIN_SCANNER_1_0", gst_scanner, FALSE);
    }
#endif
    const char *textdomaindir = getenv("TEXTDOMAINDIR");
    g_autofree char *locale_dir;
    if (textdomaindir)
        locale_dir = g_strdup(textdomaindir);
    else
        locale_dir = get_locale_dir(app_dir);
    bindtextdomain(GETTEXT_PACKAGE, locale_dir);
    bind_textdomain_codeset(GETTEXT_PACKAGE, "UTF-8");
    textdomain(GETTEXT_PACKAGE);

    g_autoptr(GApplication) app = G_APPLICATION(ghb_application_new(app_dir));
    return g_application_run(app, argc, argv);
}
