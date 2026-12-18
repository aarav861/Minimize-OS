#include <cairo.h>
#include <math.h>
static void save_png(const char *p, void (*d)(cairo_t *)) {
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 64, 64);
    cairo_t *cr = cairo_create(s); cairo_set_antialias(cr, CAIRO_ANTIALIAS_BEST);
    d(cr); cairo_surface_write_to_png(s, p); cairo_destroy(cr); cairo_surface_destroy(s);
}
static void draw_bg(cairo_t *cr, double r, double g, double b) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, 48, 16, 14, -M_PI/2, 0); cairo_arc(cr, 48, 48, 14, 0, M_PI/2);
    cairo_arc(cr, 16, 48, 14, M_PI/2, M_PI); cairo_arc(cr, 16, 16, 14, M_PI, 3*M_PI/2);
    cairo_close_path(cr); cairo_set_source_rgba(cr, r, g, b, 0.95); cairo_fill(cr);
}
static void draw_browser(cairo_t *cr) {
    draw_bg(cr, 0.16, 0.45, 0.88);
    cairo_set_source_rgb(cr, 1, 1, 1); cairo_set_line_width(cr, 3.0);
    cairo_arc(cr, 32, 32, 17, 0, 2*M_PI); cairo_stroke(cr);
    cairo_move_to(cr, 15, 32); cairo_line_to(cr, 49, 32); cairo_stroke(cr);
    cairo_save(cr); cairo_translate(cr, 32, 32); cairo_scale(cr, 0.5, 1.0);
    cairo_arc(cr, 0, 0, 17, 0, 2*M_PI); cairo_stroke(cr); cairo_restore(cr);
}
static void draw_wifi(cairo_t *cr) {
    cairo_set_source_rgb(cr, 0.92, 0.94, 0.98); cairo_set_line_width(cr, 3.8); cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (int i = 1; i <= 3; i++) { cairo_arc(cr, 32, 46, i * 9.0, -3*M_PI/4, -M_PI/4); cairo_stroke(cr); }
    cairo_arc(cr, 32, 46, 3.2, 0, 2*M_PI); cairo_fill(cr);
}
static void draw_bt(cairo_t *cr) {
    cairo_set_source_rgb(cr, 0.45, 0.72, 1.0); cairo_set_line_width(cr, 3.5); cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_move_to(cr, 23, 22); cairo_line_to(cr, 41, 40); cairo_line_to(cr, 32, 49);
    cairo_line_to(cr, 32, 15); cairo_line_to(cr, 41, 24); cairo_line_to(cr, 23, 42); cairo_stroke(cr);
}
static void draw_bat(cairo_t *cr) {
    cairo_set_source_rgb(cr, 0.35, 0.85, 0.55); cairo_set_line_width(cr, 3.0);
    cairo_rectangle(cr, 12, 21, 36, 22); cairo_stroke(cr);
    cairo_rectangle(cr, 49, 27, 4, 10); cairo_fill(cr);
    cairo_rectangle(cr, 16, 25, 26, 14); cairo_fill(cr);
}
static void draw_user(cairo_t *cr) {
    cairo_arc(cr, 32, 32, 30, 0, 2*M_PI); cairo_set_source_rgba(cr, 0.22, 0.25, 0.30, 0.92); cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.92, 0.94, 0.98);
    cairo_arc(cr, 32, 24, 10, 0, 2*M_PI); cairo_fill(cr);
    cairo_arc(cr, 32, 52, 17, M_PI, 2*M_PI); cairo_fill(cr);
}
int main(void) {
    save_png("/usr/share/icons/minimize-browser.png", draw_browser);
    save_png("/usr/share/icons/minimize-wifi.png", draw_wifi);
    save_png("/usr/share/icons/minimize-bt.png", draw_bt);
    save_png("/usr/share/icons/minimize-battery.png", draw_bat);
    save_png("/usr/share/icons/minimize-user.png", draw_user);
    return 0;
}
