#include <crypt.h>
#include <gtk/gtk.h>
#include <shadow.h>
#include <string.h>
#include <time.h>
static GtkWidget *stack, *entry, *err_label;
static char stored_hash[256];
static gboolean update_clock(gpointer data) {
    GtkWidget **lbls = (GtkWidget **)data;
    time_t now = time(NULL); struct tm *tm = localtime(&now);
    char tbuf[32], dbuf[64];
    strftime(tbuf, sizeof(tbuf), "%H:%M", tm); strftime(dbuf, sizeof(dbuf), "%A, %B %d", tm);
    gtk_label_set_text(GTK_LABEL(lbls[0]), tbuf); gtk_label_set_text(GTK_LABEL(lbls[1]), dbuf);
    return TRUE;
}
static gboolean on_curtain(GtkWidget *w, GdkEvent *ev, gpointer d) {
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "signin"); gtk_widget_grab_focus(entry); return TRUE;
}
static void try_unlock(GtkWidget *w, gpointer d) {
    const char *pw = gtk_entry_get_text(GTK_ENTRY(entry));
    char *calc = crypt(pw, stored_hash);
    if (stored_hash[0] == '\0' || (calc && strcmp(calc, stored_hash) == 0)) gtk_main_quit();
    else { gtk_label_set_text(GTK_LABEL(err_label), "The password is incorrect. Try again."); gtk_entry_set_text(GTK_ENTRY(entry), ""); gtk_widget_grab_focus(entry); }
}
int main(int argc, char **argv) {
    struct spwd *sp = getspnam("minimize");
    int force = (argc > 1 && strcmp(argv[1], "--force") == 0);
    if (!sp || !sp->sp_pwdp || !sp->sp_pwdp[0] || sp->sp_pwdp[0] == '!' || sp->sp_pwdp[0] == '*') {
        if (!force) return 0;
        stored_hash[0] = '\0';
    } else
    strncpy(stored_hash, sp->sp_pwdp, sizeof(stored_hash) - 1);
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".curtain-dim{background:rgba(10,12,16,0.28)}.signin-dim{background:rgba(12,14,18,0.68)}"
        ".w10-time{color:#fff;font-size:76px;font-weight:300}.w10-date{color:#f0f2f5;font-size:26px}"
        ".w10-hint{color:rgba(255,255,255,0.75);font-size:14px}.w10-user{color:#fff;font-size:28px;margin-top:12px}"
        ".w10-entry{background:rgba(30,34,40,0.85);color:#fff;border:2px solid rgba(255,255,255,0.55);border-radius:3px;padding:8px 12px;font-size:15px;min-width:240px}"
        ".w10-entry:focus{border-color:#3b82f6}.w10-btn{background:rgba(255,255,255,0.18);color:#fff;border:2px solid rgba(255,255,255,0.55);border-left:none;border-radius:3px;padding:8px 14px;font-size:16px}"
        ".w10-err{color:#fca5a5;font-size:13px;margin-top:8px}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);
    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE); gtk_window_fullscreen(GTK_WINDOW(win)); gtk_window_set_keep_above(GTK_WINDOW(win), TRUE);
    GdkRectangle geo; gdk_monitor_get_geometry(gdk_display_get_primary_monitor(gdk_display_get_default()), &geo);
    GtkWidget *ov = gtk_overlay_new(); gtk_container_add(GTK_CONTAINER(win), ov);
    GdkPixbuf *wp = gdk_pixbuf_new_from_file_at_scale("/usr/share/backgrounds/minimize-wallpaper.png", geo.width, geo.height, FALSE, NULL);
    if (wp) gtk_container_add(GTK_CONTAINER(ov), gtk_image_new_from_pixbuf(wp));
    stack = gtk_stack_new(); gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_SLIDE_UP); gtk_stack_set_transition_duration(GTK_STACK(stack), 250);
    gtk_overlay_add_overlay(GTK_OVERLAY(ov), stack);
    GtkWidget *cev = gtk_event_box_new(); gtk_style_context_add_class(gtk_widget_get_style_context(cev), "curtain-dim");
    GtkWidget *cbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4); gtk_widget_set_valign(cbox, GTK_ALIGN_END); gtk_widget_set_halign(cbox, GTK_ALIGN_START);
    gtk_widget_set_margin_start(cbox, 56); gtk_widget_set_margin_bottom(cbox, 56);
    static GtkWidget *lbls[2]; lbls[0] = gtk_label_new(""); lbls[1] = gtk_label_new("");
    GtkWidget *hint = gtk_label_new("Click or press any key to sign in");
    gtk_widget_set_halign(lbls[0], GTK_ALIGN_START); gtk_widget_set_halign(lbls[1], GTK_ALIGN_START); gtk_widget_set_halign(hint, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbls[0]), "w10-time"); gtk_style_context_add_class(gtk_widget_get_style_context(lbls[1]), "w10-date"); gtk_style_context_add_class(gtk_widget_get_style_context(hint), "w10-hint");
    gtk_box_pack_start(GTK_BOX(cbox), lbls[0], FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(cbox), lbls[1], FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(cbox), hint, FALSE, FALSE, 12);
    gtk_container_add(GTK_CONTAINER(cev), cbox); gtk_stack_add_named(GTK_STACK(stack), cev, "curtain");
    GtkWidget *sdim = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(sdim), "signin-dim");
    GtkWidget *cen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8); gtk_widget_set_valign(cen, GTK_ALIGN_CENTER); gtk_widget_set_halign(cen, GTK_ALIGN_CENTER);
    GdkPixbuf *av = gdk_pixbuf_new_from_file_at_scale("/usr/share/icons/minimize-user.png", 128, 128, TRUE, NULL);
    if (av) gtk_box_pack_start(GTK_BOX(cen), gtk_image_new_from_pixbuf(av), FALSE, FALSE, 0);
    GtkWidget *ul = gtk_label_new("Minimize"); gtk_style_context_add_class(gtk_widget_get_style_context(ul), "w10-user"); gtk_box_pack_start(GTK_BOX(cen), ul, FALSE, FALSE, 6);
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    entry = gtk_entry_new(); gtk_entry_set_visibility(GTK_ENTRY(entry), FALSE); gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Password"); gtk_style_context_add_class(gtk_widget_get_style_context(entry), "w10-entry");
    GtkWidget *btn = gtk_button_new_with_label("→"); gtk_style_context_add_class(gtk_widget_get_style_context(btn), "w10-btn");
    gtk_box_pack_start(GTK_BOX(row), entry, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(row), btn, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(cen), row, FALSE, FALSE, 6);
    err_label = gtk_label_new(""); gtk_style_context_add_class(gtk_widget_get_style_context(err_label), "w10-err"); gtk_box_pack_start(GTK_BOX(cen), err_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sdim), cen, TRUE, TRUE, 0); gtk_stack_add_named(GTK_STACK(stack), sdim, "signin");
    g_signal_connect(cev, "button-press-event", G_CALLBACK(on_curtain), NULL); g_signal_connect(win, "key-press-event", G_CALLBACK(on_curtain), NULL);
    g_signal_connect(entry, "activate", G_CALLBACK(try_unlock), NULL); g_signal_connect(btn, "clicked", G_CALLBACK(try_unlock), NULL);
    update_clock(lbls); g_timeout_add_seconds(1, update_clock, lbls); gtk_widget_show_all(win); gtk_main(); return 0;
}
