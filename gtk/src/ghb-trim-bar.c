/* ghb-trim-bar.c
 *
 * Copyright (C) 2026 HandBrake Team
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * HandBrake-Adw: film strip with chapter names and two handles to choose the
 * part of the title to encode. It only displays and edits a time range; the
 * owner converts it to the job range (chapters, seconds or frames).
 */

#include "ghb-trim-bar.h"

#include <adwaita.h>
#include <math.h>

#define STRIP_H    64.0
#define LABEL_H    24.0
#define HANDLE_W   12.0
#define GRAB_SLOP  14.0
#define MIN_RANGE  1.0   /* seconds */

enum { DRAG_NONE, DRAG_START, DRAG_END, DRAG_SEEK };

struct _GhbTrimBar
{
    GtkWidget parent_instance;

    double     duration;
    double     start, end;
    double     position;
    gboolean   snap;

    int        n_chapters;
    double    *chapter_starts;
    char     **chapter_names;

    int         n_thumbs;
    GdkTexture **thumbs;

    int        drag_mode;
    double     drag_x;
};

G_DEFINE_FINAL_TYPE(GhbTrimBar, ghb_trim_bar, GTK_TYPE_WIDGET)

enum { SIGNAL_RANGE_CHANGED, SIGNAL_SEEK, N_SIGNALS };
static guint signals[N_SIGNALS];

/* ------------------------------------------------------------- geometry */

static double
strip_x0 (GhbTrimBar *self)
{
    return HANDLE_W;
}

static double
strip_width (GhbTrimBar *self)
{
    return MAX(1.0, gtk_widget_get_width(GTK_WIDGET(self)) - 2 * HANDLE_W);
}

static double
time_to_x (GhbTrimBar *self, double t)
{
    if (self->duration <= 0)
        return strip_x0(self);
    return strip_x0(self) + CLAMP(t / self->duration, 0, 1) * strip_width(self);
}

static double
x_to_time (GhbTrimBar *self, double x)
{
    double f = (x - strip_x0(self)) / strip_width(self);
    return CLAMP(f, 0, 1) * self->duration;
}

static double
snap_time (GhbTrimBar *self, double t)
{
    if (!self->snap || self->n_chapters == 0)
        return t;
    double best = t, dist = G_MAXDOUBLE;
    for (int ii = 0; ii <= self->n_chapters; ii++)
    {
        double b = ii < self->n_chapters ? self->chapter_starts[ii]
                                         : self->duration;
        if (fabs(b - t) < dist)
        {
            dist = fabs(b - t);
            best = b;
        }
    }
    return best;
}

/* ------------------------------------------------------------- drawing */

static void
get_colors (GhbTrimBar *self, GdkRGBA *fg, GdkRGBA *accent)
{
    gtk_widget_get_color(GTK_WIDGET(self), fg);
    AdwStyleManager *sm = adw_style_manager_get_default();
    g_autoptr(GdkRGBA) a = adw_style_manager_get_accent_color_rgba(sm);
    *accent = *a;
}

static void
append_texture_cover (GtkSnapshot *snap, GdkTexture *tex,
                      const graphene_rect_t *tile)
{
    double tw = gdk_texture_get_width(tex);
    double th = gdk_texture_get_height(tex);
    double scale = MAX(tile->size.width / tw, tile->size.height / th);
    double w = tw * scale, h = th * scale;
    graphene_rect_t dst = GRAPHENE_RECT_INIT(
        tile->origin.x + (tile->size.width - w) / 2,
        tile->origin.y + (tile->size.height - h) / 2, w, h);

    gtk_snapshot_push_clip(snap, tile);
    gtk_snapshot_append_scaled_texture(snap, tex, GSK_SCALING_FILTER_TRILINEAR,
                                       &dst);
    gtk_snapshot_pop(snap);
}

static void
ghb_trim_bar_snapshot (GtkWidget *widget, GtkSnapshot *snap)
{
    GhbTrimBar *self = GHB_TRIM_BAR(widget);
    GdkRGBA fg, accent;
    get_colors(self, &fg, &accent);

    double x0 = strip_x0(self), sw = strip_width(self);
    graphene_rect_t strip = GRAPHENE_RECT_INIT(x0, 0, sw, STRIP_H);
    GskRoundedRect rstrip;
    gsk_rounded_rect_init_from_rect(&rstrip, &strip, 6);

    /* Film strip */
    gtk_snapshot_push_rounded_clip(snap, &rstrip);
    GdkRGBA bg = { 0.1, 0.1, 0.12, 1.0 };
    gtk_snapshot_append_color(snap, &bg, &strip);
    if (self->n_thumbs > 0)
    {
        double tile_w = sw / self->n_thumbs;
        for (int ii = 0; ii < self->n_thumbs; ii++)
        {
            if (self->thumbs[ii] == NULL)
                continue;
            graphene_rect_t tile = GRAPHENE_RECT_INIT(x0 + ii * tile_w, 0,
                                                      ceil(tile_w), STRIP_H);
            append_texture_cover(snap, self->thumbs[ii], &tile);
        }
    }

    /* Chapter separators */
    GdkRGBA sep = { 0, 0, 0, 0.55 };
    for (int ii = 1; ii < self->n_chapters; ii++)
    {
        double x = time_to_x(self, self->chapter_starts[ii]);
        graphene_rect_t r = GRAPHENE_RECT_INIT(x - 1, 0, 2, STRIP_H);
        gtk_snapshot_append_color(snap, &sep, &r);
    }

    /* Dim what is outside the range */
    double xs = time_to_x(self, self->start);
    double xe = time_to_x(self, self->end);
    GdkRGBA dim = { 0, 0, 0, 0.6 };
    graphene_rect_t left = GRAPHENE_RECT_INIT(x0, 0, MAX(0, xs - x0), STRIP_H);
    graphene_rect_t right = GRAPHENE_RECT_INIT(xe, 0, MAX(0, x0 + sw - xe), STRIP_H);
    gtk_snapshot_append_color(snap, &dim, &left);
    gtk_snapshot_append_color(snap, &dim, &right);
    gtk_snapshot_pop(snap);

    /* Selection frame and handles */
    graphene_rect_t frame = GRAPHENE_RECT_INIT(xs - HANDLE_W, 0,
                                               xe - xs + 2 * HANDLE_W, STRIP_H);
    GskRoundedRect rframe;
    gsk_rounded_rect_init_from_rect(&rframe, &frame, 8);
    float widths[4] = { 3, 3, 3, 3 };
    GdkRGBA colors[4] = { accent, accent, accent, accent };
    gtk_snapshot_append_border(snap, &rframe, widths, colors);

    GskRoundedRect hl, hr;
    graphene_size_t r8 = GRAPHENE_SIZE_INIT(8, 8), r0 = GRAPHENE_SIZE_INIT(0, 0);
    graphene_rect_t lrect = GRAPHENE_RECT_INIT(xs - HANDLE_W, 0, HANDLE_W, STRIP_H);
    graphene_rect_t rrect = GRAPHENE_RECT_INIT(xe, 0, HANDLE_W, STRIP_H);
    gsk_rounded_rect_init(&hl, &lrect, &r8, &r0, &r0, &r8);
    gsk_rounded_rect_init(&hr, &rrect, &r0, &r8, &r8, &r0);
    gtk_snapshot_push_rounded_clip(snap, &hl);
    gtk_snapshot_append_color(snap, &accent, &lrect);
    gtk_snapshot_pop(snap);
    gtk_snapshot_push_rounded_clip(snap, &hr);
    gtk_snapshot_append_color(snap, &accent, &rrect);
    gtk_snapshot_pop(snap);

    GdkRGBA white = { 1, 1, 1, 0.95 };
    graphene_rect_t gl = GRAPHENE_RECT_INIT(xs - HANDLE_W / 2 - 1, STRIP_H / 2 - 10, 2, 20);
    graphene_rect_t gr = GRAPHENE_RECT_INIT(xe + HANDLE_W / 2 - 1, STRIP_H / 2 - 10, 2, 20);
    gtk_snapshot_append_color(snap, &white, &gl);
    gtk_snapshot_append_color(snap, &white, &gr);

    /* Playhead */
    if (self->position >= 0 && self->duration > 0)
    {
        double xp = time_to_x(self, self->position);
        graphene_rect_t ph = GRAPHENE_RECT_INIT(xp - 1, -2, 2, STRIP_H + 4);
        gtk_snapshot_append_color(snap, &white, &ph);
    }

    /* Chapter names */
    if (self->n_chapters > 1 && self->chapter_names != NULL)
    {
        for (int ii = 0; ii < self->n_chapters; ii++)
        {
            const char *name = self->chapter_names[ii];
            if (name == NULL || name[0] == 0)
                continue;
            double cs = self->chapter_starts[ii];
            double ce = ii + 1 < self->n_chapters ?
                        self->chapter_starts[ii + 1] : self->duration;
            double xa = time_to_x(self, cs), xb = time_to_x(self, ce);
            double seg = xb - xa - 6;
            if (seg < 12)
                continue;

            PangoLayout *layout = gtk_widget_create_pango_layout(widget, name);
            pango_layout_set_width(layout, seg * PANGO_SCALE);
            pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
            pango_layout_set_alignment(layout, PANGO_ALIGN_CENTER);

            double mid = (cs + ce) / 2;
            GdkRGBA c = fg;
            if (mid < self->start || mid > self->end)
                c.alpha *= 0.5;

            gtk_snapshot_save(snap);
            gtk_snapshot_translate(snap, &GRAPHENE_POINT_INIT(xa + 3, STRIP_H + 4));
            gtk_snapshot_append_layout(snap, layout, &c);
            gtk_snapshot_restore(snap);
            g_object_unref(layout);
        }
    }
}

static void
ghb_trim_bar_measure (GtkWidget *widget, GtkOrientation orientation,
                      int for_size, int *minimum, int *natural,
                      int *minimum_baseline, int *natural_baseline)
{
    GhbTrimBar *self = GHB_TRIM_BAR(widget);
    if (orientation == GTK_ORIENTATION_HORIZONTAL)
    {
        *minimum = 120;
        *natural = 600;
    }
    else
    {
        int h = STRIP_H + (self->n_chapters > 1 ? LABEL_H : 4);
        *minimum = *natural = h;
    }
}

/* ------------------------------------------------------------- input */

static int
hit_test (GhbTrimBar *self, double x, double y)
{
    double xs = time_to_x(self, self->start);
    double xe = time_to_x(self, self->end);
    double hs = xs - HANDLE_W / 2, he = xe + HANDLE_W / 2;
    if (y > STRIP_H + 4)
        return DRAG_SEEK;
    if (fabs(x - hs) <= GRAB_SLOP && fabs(x - hs) <= fabs(x - he))
        return DRAG_START;
    if (fabs(x - he) <= GRAB_SLOP)
        return DRAG_END;
    return DRAG_SEEK;
}

static void
drag_to (GhbTrimBar *self, double x)
{
    double t = x_to_time(self, x);
    switch (self->drag_mode)
    {
        case DRAG_START:
            t = snap_time(self, t);
            self->start = CLAMP(t, 0, MAX(0, self->end - MIN_RANGE));
            g_signal_emit(self, signals[SIGNAL_SEEK], 0, self->start);
            break;
        case DRAG_END:
            t = snap_time(self, t);
            self->end = CLAMP(t, MIN(self->duration, self->start + MIN_RANGE),
                              self->duration);
            g_signal_emit(self, signals[SIGNAL_SEEK], 0, self->end);
            break;
        case DRAG_SEEK:
            g_signal_emit(self, signals[SIGNAL_SEEK], 0, t);
            break;
    }
    gtk_widget_queue_draw(GTK_WIDGET(self));
}

static void
drag_begin_cb (GtkGestureDrag *gesture, double x, double y, GhbTrimBar *self)
{
    if (self->duration <= 0)
    {
        self->drag_mode = DRAG_NONE;
        return;
    }
    self->drag_mode = hit_test(self, x, y);
    self->drag_x = x;
    if (self->drag_mode == DRAG_START)
        self->drag_x = time_to_x(self, self->start) - HANDLE_W / 2;
    else if (self->drag_mode == DRAG_END)
        self->drag_x = time_to_x(self, self->end) + HANDLE_W / 2;
    else
        drag_to(self, x);
}

static void
drag_update_cb (GtkGestureDrag *gesture, double dx, double dy, GhbTrimBar *self)
{
    if (self->drag_mode == DRAG_NONE)
        return;
    double x = self->drag_x + dx;
    if (self->drag_mode == DRAG_START)
        x += HANDLE_W / 2;
    else if (self->drag_mode == DRAG_END)
        x -= HANDLE_W / 2;
    drag_to(self, x);
}

static void
drag_end_cb (GtkGestureDrag *gesture, double dx, double dy, GhbTrimBar *self)
{
    if (self->drag_mode == DRAG_START || self->drag_mode == DRAG_END)
        g_signal_emit(self, signals[SIGNAL_RANGE_CHANGED], 0,
                      self->start, self->end);
    self->drag_mode = DRAG_NONE;
}

static void
motion_cb (GtkEventControllerMotion *motion, double x, double y,
           GhbTrimBar *self)
{
    int mode = hit_test(self, x, y);
    gtk_widget_set_cursor_from_name(GTK_WIDGET(self),
        (mode == DRAG_START || mode == DRAG_END) ? "ew-resize" : "pointer");
}

/* ------------------------------------------------------------- object */

static void
free_chapters (GhbTrimBar *self)
{
    g_clear_pointer(&self->chapter_starts, g_free);
    g_clear_pointer(&self->chapter_names, g_strfreev);
    self->n_chapters = 0;
}

void
ghb_trim_bar_clear_thumbnails (GhbTrimBar *self)
{
    for (int ii = 0; ii < self->n_thumbs; ii++)
        g_clear_object(&self->thumbs[ii]);
    g_clear_pointer(&self->thumbs, g_free);
    self->n_thumbs = 0;
    gtk_widget_queue_draw(GTK_WIDGET(self));
}

static void
ghb_trim_bar_dispose (GObject *object)
{
    GhbTrimBar *self = GHB_TRIM_BAR(object);
    ghb_trim_bar_clear_thumbnails(self);
    free_chapters(self);
    G_OBJECT_CLASS(ghb_trim_bar_parent_class)->dispose(object);
}

static void
ghb_trim_bar_class_init (GhbTrimBarClass *klass)
{
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass *widget_class = GTK_WIDGET_CLASS(klass);

    object_class->dispose = ghb_trim_bar_dispose;
    widget_class->snapshot = ghb_trim_bar_snapshot;
    widget_class->measure = ghb_trim_bar_measure;

    signals[SIGNAL_RANGE_CHANGED] = g_signal_new("range-changed",
        G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST, 0, NULL, NULL, NULL,
        G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
    signals[SIGNAL_SEEK] = g_signal_new("seek",
        G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST, 0, NULL, NULL, NULL,
        G_TYPE_NONE, 1, G_TYPE_DOUBLE);

    gtk_widget_class_set_css_name(widget_class, "ghb-trim-bar");
    gtk_widget_class_set_accessible_role(widget_class, GTK_ACCESSIBLE_ROLE_GROUP);
}

static void
ghb_trim_bar_init (GhbTrimBar *self)
{
    self->position = -1;
    self->snap = FALSE;

    GtkGesture *drag = gtk_gesture_drag_new();
    g_signal_connect(drag, "drag-begin", G_CALLBACK(drag_begin_cb), self);
    g_signal_connect(drag, "drag-update", G_CALLBACK(drag_update_cb), self);
    g_signal_connect(drag, "drag-end", G_CALLBACK(drag_end_cb), self);
    gtk_widget_add_controller(GTK_WIDGET(self), GTK_EVENT_CONTROLLER(drag));

    GtkEventController *motion = gtk_event_controller_motion_new();
    g_signal_connect(motion, "motion", G_CALLBACK(motion_cb), self);
    gtk_widget_add_controller(GTK_WIDGET(self), motion);
}

GtkWidget *
ghb_trim_bar_new (void)
{
    return g_object_new(GHB_TYPE_TRIM_BAR, NULL);
}

void
ghb_trim_bar_set_duration (GhbTrimBar *self, double seconds)
{
    self->duration = MAX(0, seconds);
    gtk_widget_queue_draw(GTK_WIDGET(self));
}

void
ghb_trim_bar_set_chapters (GhbTrimBar *self, const double *starts,
                           const char * const *names, int count)
{
    free_chapters(self);
    if (count > 0)
    {
        self->n_chapters = count;
        self->chapter_starts = g_memdup2(starts, sizeof(double) * count);
        self->chapter_names = g_new0(char *, count + 1);
        for (int ii = 0; ii < count; ii++)
            self->chapter_names[ii] = g_strdup(names ? names[ii] : NULL);
    }
    gtk_widget_queue_resize(GTK_WIDGET(self));
}

void
ghb_trim_bar_set_range (GhbTrimBar *self, double start, double end)
{
    if (self->drag_mode == DRAG_START || self->drag_mode == DRAG_END)
        return; // don't fight the user while dragging
    self->start = start;
    self->end = end;
    gtk_widget_queue_draw(GTK_WIDGET(self));
}

void
ghb_trim_bar_get_range (GhbTrimBar *self, double *start, double *end)
{
    *start = self->start;
    *end = self->end;
}

void
ghb_trim_bar_set_thumbnail (GhbTrimBar *self, int index, int count,
                            GdkTexture *texture)
{
    if (count != self->n_thumbs)
    {
        ghb_trim_bar_clear_thumbnails(self);
        self->n_thumbs = count;
        self->thumbs = g_new0(GdkTexture *, count);
    }
    if (index >= 0 && index < count)
    {
        g_set_object(&self->thumbs[index], texture);
        gtk_widget_queue_draw(GTK_WIDGET(self));
    }
}

void
ghb_trim_bar_set_position (GhbTrimBar *self, double seconds)
{
    self->position = seconds;
    gtk_widget_queue_draw(GTK_WIDGET(self));
}

void
ghb_trim_bar_set_snap_to_chapters (GhbTrimBar *self, gboolean snap)
{
    self->snap = snap;
}
