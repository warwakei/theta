#include <vte/vte.h>
#include <cstdlib>

static gboolean shortcut(GtkWidget *widget, GdkEventKey *key, gpointer) {
    auto terminal = VTE_TERMINAL(widget);
    auto mods = key->state & gtk_accelerator_get_default_mod_mask();
    if (mods == (GDK_CONTROL_MASK | GDK_SHIFT_MASK)) {
        switch (gdk_keyval_to_lower(key->keyval)) {
        case GDK_KEY_c:
            vte_terminal_copy_clipboard_format(terminal, VTE_FORMAT_TEXT);
            return TRUE;
        case GDK_KEY_v:
            vte_terminal_paste_clipboard(terminal);
            return TRUE;
        }
    }
    if (mods == GDK_CONTROL_MASK) {
        double scale = vte_terminal_get_font_scale(terminal);
        if (key->keyval == GDK_KEY_equal) scale += 0.1;
        else if (key->keyval == GDK_KEY_minus) scale -= 0.1;
        else if (key->keyval == GDK_KEY_0) scale = 1;
        else return FALSE;
        vte_terminal_set_font_scale(terminal, CLAMP(scale, 0.6, 2.5));
        return TRUE;
    }
    return FALSE;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    g_object_set(gtk_settings_get_default(), "gtk-application-prefer-dark-theme", TRUE, nullptr);
    g_set_application_name("Theta Terminal");
    auto window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Theta Terminal");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 480);
    auto header = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(header), TRUE);
    gtk_header_bar_set_title(GTK_HEADER_BAR(header), "Theta Terminal");
    gtk_window_set_titlebar(GTK_WINDOW(window), header);
    auto term = VTE_TERMINAL(vte_terminal_new());
    vte_terminal_set_scrollback_lines(term, 10000);
    vte_terminal_set_scroll_on_keystroke(term, TRUE);
    GdkRGBA fg{}, bg{}, cursor{};
    gdk_rgba_parse(&fg, "#eeeef7");
    gdk_rgba_parse(&bg, "#13141e");
    gdk_rgba_parse(&cursor, "#99e5d3");
    vte_terminal_set_colors(term, &fg, &bg, nullptr, 0);
    vte_terminal_set_color_cursor(term, &cursor);
    gtk_container_add(GTK_CONTAINER(window), GTK_WIDGET(term));
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), nullptr);
    g_signal_connect(term, "key-press-event", G_CALLBACK(shortcut), nullptr);
    g_signal_connect_swapped(term, "child-exited", G_CALLBACK(gtk_widget_destroy), window);
    gtk_widget_show_all(window);
    char *args[] = {vte_get_user_shell(), nullptr};
    if (!args[0]) args[0] = g_strdup("/bin/sh");
    vte_terminal_spawn_async(term, VTE_PTY_DEFAULT, nullptr, args, nullptr,
        G_SPAWN_DEFAULT, nullptr, nullptr, nullptr, -1, nullptr,
        [](VteTerminal *t, GPid, GError *err, gpointer) {
            if (t && err) vte_terminal_feed(t, err->message, -1);
        }, nullptr);
    g_free(args[0]);
    gtk_main();
}
