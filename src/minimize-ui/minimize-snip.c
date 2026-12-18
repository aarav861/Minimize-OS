#include <gtk/gtk.h>
#include <stdio.h>
#include <time.h>

static GtkWidget *win, *preview;
static GdkPixbuf *shot = NULL;

static void take_shot(GtkWidget *w, gpointer d) {
    gtk_widget_hide(win);
    while (gtk_events_pending()) gtk_main_iteration();
    g_usleep(250000);
    GdkWindow *root = gdk_get_default_root_window();
    int rw = gdk_window_get_width(root), rh = gdk_window_get_height(root);
    if (shot) g_object_unref(shot);
    shot = gdk_pixbuf_get_from_window(root, 0, 0, rw, rh);
    if (shot) {
        GdkPixbuf *scaled = gdk_pixbuf_scale_simple(shot, 620, 360, GDK_INTERP_BILINEAR);
        gtk_image_set_from_pixbuf(GTK_IMAGE(preview), scaled);
        g_object_unref(scaled);
    }
    gtk_widget_show_all(win);
}

static void save_shot(GtkWidget *w, gpointer d) {
    if (!shot) return;
    GtkWidget *dlg = gtk_file_chooser_dialog_new("Save Screenshot", GTK_WINDOW(win),
        GTK_FILE_CHOOSER_ACTION_SAVE, "_Cancel", GTK_RESPONSE_CANCEL, "_Save", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dlg), "/home/minimize/Pictures");
    char defname[64];
    snprintf(defname, sizeof(defname), "Screenshot_%ld.png", (long)time(NULL));
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg), defname);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        gdk_pixbuf_save(shot, fn, "png", NULL, NULL);
        g_free(fn);
    }
    gtk_widget_destroy(dlg);
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Screenshot");
    gtk_window_set_default_size(GTK_WINDOW(win), 650, 430);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 10);
    gtk_container_add(GTK_CONTAINER(win), vb);

    GtkWidget *tb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *b_new = gtk_button_new_with_label("+ Capture");
    GtkWidget *b_sav = gtk_button_new_with_label("Save Screenshot...");
    g_signal_connect(b_new, "clicked", G_CALLBACK(take_shot), NULL);
    g_signal_connect(b_sav, "clicked", G_CALLBACK(save_shot), NULL);
    gtk_box_pack_start(GTK_BOX(tb), b_new, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tb), b_sav, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), tb, FALSE, FALSE, 0);

    preview = gtk_image_new();
    gtk_box_pack_start(GTK_BOX(vb), preview, TRUE, TRUE, 0);
    take_shot(NULL, NULL);
    gtk_main();
    return 0;
}
