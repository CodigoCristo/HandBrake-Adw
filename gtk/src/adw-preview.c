/* adw-preview.c
 *
 * Copyright (C) 2026 HandBrake Team
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * HandBrake-Adw: video player and trim bar of the main window.
 *
 * The player uses GtkMediaFile (GStreamer, decoding through gst-libav /
 * FFmpeg). The trim bar shows libhb's scan previews as a film strip and
 * edits the job range through ghb_set_range_seconds(), so the encode range
 * keeps following the same rules as the start/end spin buttons.
 */

#include "callbacks.h"
#include "application.h"
#include "ghb-trim-bar.h"
#include "hb-backend.h"
#include "jobdict.h"
#include "presets.h"
#include "settings.h"
#include "values.h"

typedef struct
{
    GhbTrimBar     *trim;
    GtkStack       *stack;
    GtkPicture     *picture;
    GtkWidget      *play_button;
    GtkLabel       *fragment_label;
    GtkMediaStream *stream;

    char           *source_path;
    int             title_id;
    guint           thumb_source;
    int             thumb_next;
    int             thumb_count;
    double          range_start, range_end, duration;
} AdwPreview;

static AdwPreview preview;

/* ------------------------------------------------------------- helpers */

static char *
format_time (double seconds, gboolean with_hours)
{
    int s = (int) (seconds + 0.5);
    if (with_hours)
        return g_strdup_printf("%d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
    return g_strdup_printf("%02d:%02d", s / 60, s % 60);
}

static void
update_fragment_label (void)
{
    gboolean hours = preview.duration >= 3600;
    g_autofree char *len = format_time(preview.range_end - preview.range_start, hours);
    g_autofree char *markup = NULL;

    if (preview.range_start <= 0.5 && preview.range_end >= preview.duration - 0.5)
    {
        markup = g_markup_printf_escaped("<b>%s</b>  <span alpha=\"64%%\">%s</span>",
                                         _("Full video"), len);
    }
    else
    {
        g_autofree char *a = format_time(preview.range_start, hours);
        g_autofree char *b = format_time(preview.range_end, hours);
        g_autofree char *range = g_strdup_printf(_("%s to %s (%s)"), a, b, len);
        markup = g_markup_printf_escaped("<b>%s</b>  <span alpha=\"64%%\">%s</span>",
                                         _("Fragment"), range);
    }
    gtk_label_set_markup(preview.fragment_label, markup);
}

/* ------------------------------------------------------------- player */

static void
update_play_button (void)
{
    gboolean playing = preview.stream && gtk_media_stream_get_playing(preview.stream);
    gtk_button_set_icon_name(GTK_BUTTON(preview.play_button),
                             playing ? "media-playback-pause-symbolic"
                                     : "media-playback-start-symbolic");
    gtk_widget_set_visible(preview.play_button, !playing);
}

static void
seek_to (double seconds)
{
    if (preview.stream && gtk_media_stream_is_seekable(preview.stream))
        gtk_media_stream_seek(preview.stream, (gint64) (seconds * G_USEC_PER_SEC));
    ghb_trim_bar_set_position(preview.trim, seconds);
}

static void
stream_prepared_cb (GtkMediaStream *stream, GParamSpec *pspec, gpointer data)
{
    if (stream != preview.stream || !gtk_media_stream_is_prepared(stream))
        return;
    g_message("Player: ready (video: %s, audio: %s)",
              gtk_media_stream_has_video(stream) ? "yes" : "no",
              gtk_media_stream_has_audio(stream) ? "yes" : "no");
    if (gtk_media_stream_has_video(stream))
    {
        gtk_stack_set_visible_child_name(preview.stack, "player");
        seek_to(preview.range_start);
    }
}

// The media backend may never answer (no error, never prepared): log it so
// the activity log says why only the stills are shown.
static gboolean
stream_watchdog_cb (gpointer data)
{
    GtkMediaStream *stream = data;
    if (stream == preview.stream && !gtk_media_stream_is_prepared(stream) &&
        gtk_media_stream_get_error(stream) == NULL)
    {
        g_message("Player: %s not ready after 8 s (media backend: %s)",
                  preview.source_path ? preview.source_path : "(none)",
                  G_OBJECT_TYPE_NAME(stream));
    }
    g_object_unref(stream);
    return G_SOURCE_REMOVE;
}

static void
stream_error_cb (GtkMediaStream *stream, GParamSpec *pspec, gpointer data)
{
    if (stream != preview.stream || gtk_media_stream_get_error(stream) == NULL)
        return;
    // Discs, folders or formats GStreamer can't open: keep libhb's stills
    g_message("Player: %s", gtk_media_stream_get_error(stream)->message);
    gtk_stack_set_visible_child_name(preview.stack, "still");
}

static void
stream_timestamp_cb (GtkMediaStream *stream, GParamSpec *pspec, gpointer data)
{
    if (stream != preview.stream)
        return;
    double pos = gtk_media_stream_get_timestamp(stream) / (double) G_USEC_PER_SEC;
    ghb_trim_bar_set_position(preview.trim, pos);
    // Play only the part that will be encoded
    if (gtk_media_stream_get_playing(stream) && pos >= preview.range_end)
    {
        gtk_media_stream_pause(stream);
        seek_to(preview.range_start);
    }
}

static void
stream_playing_cb (GtkMediaStream *stream, GParamSpec *pspec, gpointer data)
{
    if (stream != preview.stream)
        return;
    // Sound only while actually playing
    gtk_media_stream_set_muted(stream, !gtk_media_stream_get_playing(stream));
    update_play_button();
}

static void
set_source (const char *path)
{
    if (preview.stream)
    {
        gtk_media_stream_pause(preview.stream);
        g_signal_handlers_disconnect_by_data(preview.stream, &preview);
        gtk_picture_set_paintable(preview.picture, NULL);
        g_clear_object(&preview.stream);
    }
    g_free(preview.source_path);
    preview.source_path = g_strdup(path);
    gtk_stack_set_visible_child_name(preview.stack, "still");

    if (path == NULL || !g_file_test(path, G_FILE_TEST_IS_REGULAR))
    {
        update_play_button();
        return;
    }

    preview.stream = gtk_media_file_new_for_filename(path);
    // Silent until the user presses Play: preparing the file and seeking
    // (opening a source, dragging the trim handles) must not make noise.
    gtk_media_stream_set_muted(preview.stream, TRUE);
    g_signal_connect(preview.stream, "notify::prepared",
                     G_CALLBACK(stream_prepared_cb), &preview);
    g_signal_connect(preview.stream, "notify::error",
                     G_CALLBACK(stream_error_cb), &preview);
    g_signal_connect(preview.stream, "notify::timestamp",
                     G_CALLBACK(stream_timestamp_cb), &preview);
    g_signal_connect(preview.stream, "notify::playing",
                     G_CALLBACK(stream_playing_cb), &preview);
    gtk_picture_set_paintable(preview.picture, GDK_PAINTABLE(preview.stream));
    g_message("Player: opening with %s", G_OBJECT_TYPE_NAME(preview.stream));
    g_timeout_add_seconds(8, stream_watchdog_cb, g_object_ref(preview.stream));
    update_play_button();
}

static void
toggle_play (void)
{
    if (preview.stream == NULL || !gtk_media_stream_is_prepared(preview.stream))
        return;
    if (gtk_media_stream_get_playing(preview.stream))
    {
        gtk_media_stream_pause(preview.stream);
        return;
    }
    double pos = gtk_media_stream_get_timestamp(preview.stream) / (double) G_USEC_PER_SEC;
    if (pos < preview.range_start || pos >= preview.range_end - 0.05)
        seek_to(preview.range_start);
    gtk_media_stream_set_muted(preview.stream, FALSE);
    gtk_media_stream_play(preview.stream);
}

static void
play_clicked_cb (GtkButton *button, gpointer data)
{
    toggle_play();
}

static void
picture_pressed_cb (GtkGestureClick *gesture, int n_press, double x, double y,
                    gpointer data)
{
    toggle_play();
}

/* ------------------------------------------------------------- thumbnails */

static gboolean
thumbnail_idle_cb (gpointer data)
{
    signal_user_data_t *ud = ghb_ud();

    if (preview.thumb_next >= preview.thumb_count)
    {
        preview.thumb_source = 0;
        return G_SOURCE_REMOVE;
    }
    int index = preview.thumb_next++;
    GdkPixbuf *pix = ghb_get_preview_image(index, ud);
    if (pix != NULL)
    {
        int h = 128;
        int w = MAX(1, gdk_pixbuf_get_width(pix) * h / MAX(1, gdk_pixbuf_get_height(pix)));
        GdkPixbuf *small = gdk_pixbuf_scale_simple(pix, w, h, GDK_INTERP_BILINEAR);
        GdkTexture *tex = gdk_texture_new_for_pixbuf(small);
        ghb_trim_bar_set_thumbnail(preview.trim, index, preview.thumb_count, tex);
        g_object_unref(tex);
        g_object_unref(small);
        g_object_unref(pix);
    }
    return G_SOURCE_CONTINUE;
}

static void
start_thumbnails (void)
{
    signal_user_data_t *ud = ghb_ud();

    if (preview.thumb_source)
        g_source_remove(preview.thumb_source);
    ghb_trim_bar_clear_thumbnails(preview.trim);
    preview.thumb_count = ghb_dict_get_int(ud->prefs, "preview_count");
    if (preview.thumb_count <= 0)
        preview.thumb_count = 10;
    preview.thumb_next = 0;
    preview.thumb_source = g_idle_add_full(G_PRIORITY_LOW, thumbnail_idle_cb,
                                           NULL, NULL);
}

/* ------------------------------------------------------------- chapters */

static void
load_chapters (void)
{
    signal_user_data_t *ud = ghb_ud();
    GhbValue *chapters = ghb_get_job_chapter_list(ud->settings);
    int n = ghb_array_len(chapters);
    g_autofree double *starts = g_new0(double, MAX(1, n));
    g_autofree const char **names = g_new0(const char *, MAX(1, n) + 1);
    double t = 0;

    for (int ii = 0; ii < n; ii++)
    {
        GhbValue *ch = ghb_array_get(chapters, ii);
        starts[ii] = t;
        names[ii] = ghb_dict_get_string(ch, "Name");
        t += ghb_dict_get_int(ghb_dict_get(ch, "Duration"), "Ticks") / 90000.0;
    }
    ghb_trim_bar_set_chapters(preview.trim, starts, names, n);
}

/* ------------------------------------------------------------- public */

static void
trim_range_changed_cb (GhbTrimBar *trim, double start, double end, gpointer data)
{
    ghb_set_range_seconds(start, end);
}

static void
trim_seek_cb (GhbTrimBar *trim, double seconds, gpointer data)
{
    if (preview.stream && gtk_media_stream_get_playing(preview.stream))
        gtk_media_stream_pause(preview.stream);
    seek_to(seconds);
}

static void
use_all_clicked_cb (GtkButton *button, gpointer data)
{
    if (preview.duration > 0)
        ghb_set_range_seconds(0, preview.duration);
}

static void
sidebar_close_clicked_cb (GtkButton *button, gpointer data)
{
    adw_overlay_split_view_set_show_sidebar(
        ADW_OVERLAY_SPLIT_VIEW(ghb_builder_widget("split_view")), FALSE);
}

/* ------------------------------------------------------------- dimensions */

/*
 * "Change Dimensions" switch of the Dimensions page. When it is off the
 * output keeps the source's storage size, pixel aspect, framing and
 * orientation, whatever the preset says: these are the job settings that
 * make libhb produce exactly the original picture.
 */
static gboolean dims_applying = FALSE;

static void
dims_apply_original (void)
{
    signal_user_data_t *ud = ghb_ud();
    if (dims_applying || ghb_dict_get_bool(ud->prefs, "AdwChangeDimensions"))
        return;
    dims_applying = TRUE;
    ghb_ui_update("PicturePAR", ghb_string_value("auto"));
    ghb_ui_update("resolution_limit", ghb_string_value("none"));
    ghb_ui_update("PictureUseMaximumSize", ghb_boolean_value(TRUE));
    ghb_ui_update("PictureAllowUpscaling", ghb_boolean_value(FALSE));
    ghb_ui_update("crop_mode", ghb_string_value("none"));
    ghb_ui_update("PicturePadMode", ghb_string_value("none"));
    ghb_ui_update("rotate", ghb_string_value("0"));
    ghb_ui_update("hflip", ghb_boolean_value(FALSE));
    dims_applying = FALSE;
}

static void
dims_switch_cb (AdwSwitchRow *row, GParamSpec *pspec, gpointer data)
{
    signal_user_data_t *ud = ghb_ud();
    gboolean change = adw_switch_row_get_active(row);
    ghb_dict_set_bool(ud->prefs, "AdwChangeDimensions", change);
    ghb_pref_save(ud->prefs, "AdwChangeDimensions");
    if (!change)
        dims_apply_original();
}

/* Called after a preset or title has been loaded into the settings */
void
ghb_adw_dimensions_reapply (void)
{
    dims_apply_original();
}

void
ghb_adw_preview_init (void)
{
    preview.title_id = -1;
    preview.stack = GTK_STACK(ghb_builder_widget("preview_stack"));
    preview.picture = GTK_PICTURE(ghb_builder_widget("player_picture"));
    preview.play_button = ghb_builder_widget("player_play_button");
    preview.fragment_label = GTK_LABEL(ghb_builder_widget("fragment_label"));

    preview.trim = GHB_TRIM_BAR(ghb_trim_bar_new());
    gtk_widget_set_hexpand(GTK_WIDGET(preview.trim), TRUE);
    gtk_box_append(GTK_BOX(ghb_builder_widget("trim_bar_box")),
                   GTK_WIDGET(preview.trim));
    g_signal_connect(preview.trim, "range-changed",
                     G_CALLBACK(trim_range_changed_cb), NULL);
    g_signal_connect(preview.trim, "seek", G_CALLBACK(trim_seek_cb), NULL);

    g_signal_connect(preview.play_button, "clicked",
                     G_CALLBACK(play_clicked_cb), NULL);
    g_signal_connect(ghb_builder_widget("use_all_button"), "clicked",
                     G_CALLBACK(use_all_clicked_cb), NULL);
    g_signal_connect(ghb_builder_widget("sidebar_close_button"), "clicked",
                     G_CALLBACK(sidebar_close_clicked_cb), NULL);

    AdwSwitchRow *dims = ADW_SWITCH_ROW(ghb_builder_widget("dims_change_switch"));
    adw_switch_row_set_active(dims,
        ghb_dict_get_bool(ghb_ud()->prefs, "AdwChangeDimensions"));
    g_signal_connect(dims, "notify::active", G_CALLBACK(dims_switch_cb), NULL);

    GtkGesture *click = gtk_gesture_click_new();
    g_signal_connect(click, "pressed", G_CALLBACK(picture_pressed_cb), NULL);
    gtk_widget_add_controller(GTK_WIDGET(preview.picture),
                              GTK_EVENT_CONTROLLER(click));
}

void
ghb_adw_preview_update (void)
{
    signal_user_data_t *ud = ghb_ud();
    if (preview.trim == NULL)
        return;

    int title_id = ghb_dict_get_int(ud->settings, "title");
    int titleindex;
    const hb_title_t *title = ghb_lookup_title(title_id, &titleindex);
    double start = 0, end = 0, duration = 0;

    if (title == NULL || !ghb_get_range_seconds(&start, &end, &duration))
    {
        preview.title_id = -1;
        set_source(NULL);
        ghb_trim_bar_set_duration(preview.trim, 0);
        ghb_trim_bar_set_chapters(preview.trim, NULL, NULL, 0);
        ghb_trim_bar_clear_thumbnails(preview.trim);
        gtk_label_set_text(preview.fragment_label, "");
        return;
    }

    if (title_id != preview.title_id ||
        g_strcmp0(title->path, preview.source_path))
    {
        preview.title_id = title_id;
        ghb_trim_bar_set_duration(preview.trim, duration);
        set_source(title->path);
        start_thumbnails();
    }
    load_chapters();

    preview.duration = duration;
    preview.range_start = start;
    preview.range_end = end;
    ghb_trim_bar_set_snap_to_chapters(preview.trim,
        ghb_settings_combo_int(ud->settings, "PtoPType") == 0);
    ghb_trim_bar_set_range(preview.trim, start, end);
    update_fragment_label();
}
