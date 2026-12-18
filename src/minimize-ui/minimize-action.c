#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>

static int night_on = 0;

static void on_vol(GtkRange *r, gpointer d) {
    int v = (int)gtk_range_get_value(r);
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "(amixer sset Master %d%% unmute; amixer sset PCM %d%% unmute) >/dev/null 2>&1 &", v, v);
    system(cmd);
}

static void on_night(GtkWidget *w, gpointer d) {
    night_on = !night_on;
    if (night_on)
        system("OUT=$(xrandr | awk '/ connected/{print $1;exit}'); [ -n \"$OUT\" ] && xrandr --output \"$OUT\" --gamma 1.0:0.88:0.72 >/dev/null 2>&1 &");
    else
        system("OUT=$(xrandr | awk '/ connected/{print $1;exit}'); [ -n \"$OUT\" ] && xrandr --output \"$OUT\" --gamma 1.0:1.0:1.0 >/dev/null 2>&1 &");
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".ac-win{background:rgba(20,22,28,0.95);color:#f3f4f6;border-left:1px solid rgba(255,255,255,0.14)}"
        ".ac-h1{font-size:18px;font-weight:700;color:#fff}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    GdkRectangle geo;
    gdk_monitor_get_geometry(gdk_display_get_primary_monitor(gdk_display_get_default()), &geo);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_set_keep_above(GTK_WINDOW(win), TRUE);
    gtk_window_set_default_size(GTK_WINDOW(win), 340, geo.height - 96);
    gtk_window_move(GTK_WINDOW(win), geo.width - 352, 12);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "ac-win");
    g_signal_connect(win, "key-press-event", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 18);
    gtk_container_add(GTK_CONTAINER(win), vb);

    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *t = gtk_label_new("Control Center");
    gtk_style_context_add_class(gtk_widget_get_style_context(t), "ac-h1");
    GtkWidget *xbtn = gtk_button_new_with_label("✕");
    g_signal_connect(xbtn, "clicked", G_CALLBACK(gtk_main_quit), NULL);
    gtk_box_pack_start(GTK_BOX(top), t, TRUE, TRUE, 0);
    gtk_widget_set_halign(t, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(top), xbtn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), top, FALSE, FALSE, 4);

    gtk_box_pack_start(GTK_BOX(vb), gtk_label_new("Master Volume"), FALSE, FALSE, 0);
    GtkWidget *vol = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 5);
    gtk_range_set_value(GTK_RANGE(vol), 85);
    g_signal_connect(vol, "value-changed", G_CALLBACK(on_vol), NULL);
    gtk_box_pack_start(GTK_BOX(vb), vol, FALSE, FALSE, 0);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);

    GtkWidget *bw = gtk_button_new_with_label("Wi-Fi");
    GtkWidget *bb = gtk_button_new_with_label("Bluetooth");
    GtkWidget *bn = gtk_button_new_with_label("Night Light");
    GtkWidget *bs = gtk_button_new_with_label("All Settings");
    GtkWidget *bl = gtk_button_new_with_label("Lock (Win+L)");
    GtkWidget *bp = gtk_button_new_with_label("Power");

    g_signal_connect_swapped(bw, "clicked", G_CALLBACK(system), "/usr/local/bin/minimize-wifi &");
    g_signal_connect_swapped(bb, "clicked", G_CALLBACK(system), "/usr/local/bin/minimize-bt &");
    g_signal_connect(bn, "clicked", G_CALLBACK(on_night), NULL);
    g_signal_connect_swapped(bs, "clicked", G_CALLBACK(system), "/usr/local/bin/minimize-settings &");
    g_signal_connect_swapped(bl, "clicked", G_CALLBACK(system), "/usr/local/bin/minimize-lock --force &");
    g_signal_connect_swapped(bp, "clicked", G_CALLBACK(system), "/usr/local/bin/minimize-power &");

    gtk_grid_attach(GTK_GRID(grid), bw, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), bb, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), bn, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), bs, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), bl, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), bp, 1, 2, 1, 1);
    gtk_box_pack_end(GTK_BOX(vb), grid, FALSE, FALSE, 0);

    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
