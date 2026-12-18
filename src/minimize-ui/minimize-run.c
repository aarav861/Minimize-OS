#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

static GtkWidget *win, *entry;

static void on_ok(GtkWidget *w, gpointer d) {
    const char *cmd = gtk_entry_get_text(GTK_ENTRY(entry));
    if (cmd && *cmd) {
        char bg[600];
        snprintf(bg, sizeof(bg), "%s >/dev/null 2>&1 &", cmd);
        system(bg);
        gtk_main_quit();
    }
}

static void on_browse(GtkWidget *w, gpointer d) {
    GtkWidget *dlg = gtk_file_chooser_dialog_new("Browse", GTK_WINDOW(win),
        GTK_FILE_CHOOSER_ACTION_OPEN, "_Cancel", GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, NULL);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        gtk_entry_set_text(GTK_ENTRY(entry), fn);
        g_free(fn);
    }
    gtk_widget_destroy(dlg);
}

static gboolean on_key(GtkWidget *w, GdkEventKey *ev, gpointer d) {
    if (ev->keyval == GDK_KEY_Escape) { gtk_main_quit(); return TRUE; }
    return FALSE;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css, ".run-win{background:#191b20;color:#f3f4f6}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Quick Run");
    gtk_window_set_default_size(GTK_WINDOW(win), 420, 165);
    gtk_window_set_resizable(GTK_WINDOW(win), FALSE);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "run-win");
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(win, "key-press-event", G_CALLBACK(on_key), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 16);
    gtk_container_add(GTK_CONTAINER(win), vb);

    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *ico = gtk_image_new_from_icon_name("system-run", GTK_ICON_SIZE_DIALOG);
    GtkWidget *lbl = gtk_label_new("Type the name of a program, folder, document, or\nInternet resource, and Minimize OS will open it for you.");
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(top), ico, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), lbl, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vb), top, FALSE, FALSE, 0);

    GtkWidget *mid = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(mid), gtk_label_new("Open:"), FALSE, FALSE, 0);
    entry = gtk_entry_new();
    g_signal_connect(entry, "activate", G_CALLBACK(on_ok), NULL);
    gtk_box_pack_start(GTK_BOX(mid), entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vb), mid, FALSE, FALSE, 0);

    GtkWidget *btns = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(btns, GTK_ALIGN_END);
    GtkWidget *b_ok = gtk_button_new_with_label("OK");
    GtkWidget *b_ca = gtk_button_new_with_label("Cancel");
    GtkWidget *b_br = gtk_button_new_with_label("Browse...");
    g_signal_connect(b_ok, "clicked", G_CALLBACK(on_ok), NULL);
    g_signal_connect(b_ca, "clicked", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(b_br, "clicked", G_CALLBACK(on_browse), NULL);
    gtk_box_pack_start(GTK_BOX(btns), b_ok, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btns), b_ca, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btns), b_br, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), btns, FALSE, FALSE, 0);

    gtk_widget_show_all(win);
    gtk_widget_grab_focus(entry);
    gtk_main();
    return 0;
}
