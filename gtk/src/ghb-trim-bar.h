/* ghb-trim-bar.h
 *
 * Copyright (C) 2026 HandBrake Team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define GHB_TYPE_TRIM_BAR (ghb_trim_bar_get_type())
G_DECLARE_FINAL_TYPE(GhbTrimBar, ghb_trim_bar, GHB, TRIM_BAR, GtkWidget)

GtkWidget *ghb_trim_bar_new (void);

void ghb_trim_bar_set_duration   (GhbTrimBar *self, double seconds);
/* starts: chapter start times in seconds, names may be NULL */
void ghb_trim_bar_set_chapters   (GhbTrimBar *self, const double *starts,
                                  const char * const *names, int count);
void ghb_trim_bar_set_range      (GhbTrimBar *self, double start, double end);
void ghb_trim_bar_get_range      (GhbTrimBar *self, double *start, double *end);
/* Takes ownership of nothing; textures are referenced. NULL clears. */
void ghb_trim_bar_set_thumbnail  (GhbTrimBar *self, int index, int count,
                                  GdkTexture *texture);
void ghb_trim_bar_clear_thumbnails (GhbTrimBar *self);
/* Playback position in seconds, < 0 hides the playhead */
void ghb_trim_bar_set_position   (GhbTrimBar *self, double seconds);
/* Snap handles to chapter boundaries while dragging */
void ghb_trim_bar_set_snap_to_chapters (GhbTrimBar *self, gboolean snap);

G_END_DECLS
