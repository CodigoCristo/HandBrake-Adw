/* color-scheme.c
 *
 * Copyright (C) 2022-2026 HandBrake Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*
 * HandBrake-Adw: the colour scheme is handled by libadwaita's
 * AdwStyleManager, which follows the desktop preference through the
 * settings portal by itself. This module keeps the old API so that the
 * rest of the code does not need to change.
 */

#include "color-scheme.h"

static AppColorScheme app_scheme = APP_PREFERS_LIGHT;

static AdwColorScheme
to_adw_scheme (AppColorScheme scheme)
{
    switch (scheme)
    {
        case APP_PREFERS_DARK:
            return ADW_COLOR_SCHEME_PREFER_DARK;
        case APP_FORCES_LIGHT:
            return ADW_COLOR_SCHEME_FORCE_LIGHT;
        case APP_FORCES_DARK:
            return ADW_COLOR_SCHEME_FORCE_DARK;
        case APP_PREFERS_LIGHT:
        default:
            return ADW_COLOR_SCHEME_DEFAULT;
    }
}

AppColorScheme
color_scheme_get_app_scheme (void)
{
    return app_scheme;
}

gboolean
color_scheme_is_dark_theme (void)
{
    return adw_style_manager_get_dark(adw_style_manager_get_default());
}

gboolean
color_scheme_toggle (void)
{
    gboolean set_dark = !color_scheme_is_dark_theme();
    color_scheme_set(set_dark ? APP_FORCES_DARK : APP_FORCES_LIGHT);
    return set_dark;
}

DesktopColorScheme
color_scheme_get_desktop_scheme (void)
{
    AdwStyleManager *manager = adw_style_manager_get_default();

    if (!adw_style_manager_get_system_supports_color_schemes(manager))
        return DESKTOP_NO_PREFERENCE;
    return adw_style_manager_get_dark(manager) ? DESKTOP_PREFERS_DARK
                                               : DESKTOP_PREFERS_LIGHT;
}

gboolean
color_scheme_set (AppColorScheme scheme)
{
    app_scheme = scheme;
    adw_style_manager_set_color_scheme(adw_style_manager_get_default(),
                                       to_adw_scheme(scheme));
    return TRUE;
}

void
color_scheme_set_async (AppColorScheme scheme)
{
    color_scheme_set(scheme);
}
