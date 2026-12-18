#include <gtk/gtk.h>
#include <stdlib.h>

static void do_cmd(GtkWidget *w, gpointer cmd) {
    system((const char *)cmd);
    gtk_main_quit();
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".pwr-win{background:#181b20;color:#fff;border:1px solid rgba(255,255,255,0.16);border-radius:14px}"
        ".pwr-btn{padding:10px 18px;font-size:14px;border-radius:8px}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Power");
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_set_default_size(GTK_WINDOW(win), 240, 190);
    gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "pwr-win");
    g_signal_connect(win, "key-press-event", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 16);
    gtk_container_add(GTK_CONTAINER(win), vb);

    const char *labels[] = {"Lock Screen", "Restart", "Shut Down", "Cancel"};
    const char *cmds[]   = {"/usr/local/bin/minimize-lock &", "sudo reboot", "sudo poweroff", "true"};
    for (int i = 0; i < 4; i++) {
        GtkWidget *b = gtk_button_new_with_label(labels[i]);
        gtk_style_context_add_class(gtk_widget_get_style_context(b), "pwr-btn");
        g_signal_connect(b, "clicked", G_CALLBACK(do_cmd), (gpointer)cmds[i]);
        gtk_box_pack_start(GTK_BOX(vb), b, TRUE, TRUE, 0);
    }
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
