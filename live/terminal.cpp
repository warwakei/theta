#include <vte/vte.h>
#include <cstdlib>
#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>

struct Search {
    VteTerminal *term;
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *entry = gtk_search_entry_new();
    GtkWidget *status = gtk_label_new("");

    void open() {
        gtk_widget_show(bar);
        gtk_widget_grab_focus(entry);
        update();
        gtk_editable_select_region(GTK_EDITABLE(entry), 0, -1);
    }

    void close() {
        gtk_widget_hide(bar);
        vte_terminal_search_set_regex(term, nullptr, 0);
        vte_terminal_unselect_all(term);
        gtk_widget_grab_focus(GTK_WIDGET(term));
    }

    void find(bool previous) {
        if (!vte_terminal_search_get_regex(term)) return;
        bool found = previous ? vte_terminal_search_find_previous(term)
                              : vte_terminal_search_find_next(term);
        // VTE can miss the current line when wrapping at a buffer boundary.
        if (!found)
            found = previous ? vte_terminal_search_find_next(term)
                             : vte_terminal_search_find_previous(term);
        gtk_label_set_text(GTK_LABEL(status), found ? "" : "No matches");
    }

    void update() {
        if (!gtk_widget_get_visible(bar)) return;
        const char *query = gtk_entry_get_text(GTK_ENTRY(entry));
        gtk_label_set_text(GTK_LABEL(status), "");
        vte_terminal_unselect_all(term);
        vte_terminal_search_set_regex(term, nullptr, 0);
        if (!*query) return;
        auto literal = g_regex_escape_string(query, -1);
        auto pattern = vte_regex_new_for_search(literal, -1,
            VTE_REGEX_FLAGS_DEFAULT | PCRE2_MULTILINE | PCRE2_CASELESS, nullptr);
        g_free(literal);
        if (!pattern) {
            gtk_label_set_text(GTK_LABEL(status), "Search unavailable");
            return;
        }
        vte_terminal_search_set_regex(term, pattern, 0);
        vte_regex_unref(pattern);
        find(true);
    }
};

static gboolean search_key(GtkWidget *, GdkEventKey *key, gpointer data) {
    auto search = static_cast<Search *>(data);
    if (key->keyval == GDK_KEY_Escape) search->close();
    else if (key->keyval == GDK_KEY_Return || key->keyval == GDK_KEY_KP_Enter)
        search->find(key->state & GDK_SHIFT_MASK);
    else return FALSE;
    return TRUE;
}

static void add_button(GtkWidget *box, const char *icon, const char *hint,
                       Search *search, GCallback callback) {
    auto button = gtk_button_new_from_icon_name(icon, GTK_ICON_SIZE_BUTTON);
    gtk_widget_set_tooltip_text(button, hint);
    gtk_widget_set_focus_on_click(button, FALSE);
    g_signal_connect(button, "clicked", callback, search);
    gtk_container_add(GTK_CONTAINER(box), button);
}

static gboolean shortcut(GtkWidget *widget, GdkEventKey *key, gpointer data) {
    auto terminal = VTE_TERMINAL(widget);
    auto mods = key->state & gtk_accelerator_get_default_mod_mask();
    if (mods == (GDK_CONTROL_MASK | GDK_SHIFT_MASK)) {
        switch (gdk_keyval_to_lower(key->keyval)) {
        case GDK_KEY_f:
            static_cast<Search *>(data)->open();
            return TRUE;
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
    Search search{term};
    add_button(header, "edit-find-symbolic", "Find in terminal (Ctrl+Shift+F)", &search,
        G_CALLBACK(+[](GtkButton *, Search *s) {
            if (gtk_widget_get_visible(s->bar)) s->close();
            else s->open();
        }));
    vte_terminal_search_set_wrap_around(term, TRUE);
    auto layout = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(window), layout);
    gtk_container_set_border_width(GTK_CONTAINER(search.bar), 7);
    gtk_entry_set_placeholder_text(GTK_ENTRY(search.entry), "Find in terminal");
    gtk_box_pack_start(GTK_BOX(search.bar), search.entry, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(search.bar), search.status);
    add_button(search.bar, "go-up-symbolic", "Previous (Shift+Enter)", &search,
        G_CALLBACK(+[](GtkButton *, Search *s) { s->find(true); }));
    add_button(search.bar, "go-down-symbolic", "Next (Enter)", &search,
        G_CALLBACK(+[](GtkButton *, Search *s) { s->find(false); }));
    add_button(search.bar, "window-close-symbolic", "Close (Esc)", &search,
        G_CALLBACK(+[](GtkButton *, Search *s) { s->close(); }));
    gtk_box_pack_start(GTK_BOX(layout), search.bar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(layout), GTK_WIDGET(term), TRUE, TRUE, 0);
    g_signal_connect(search.entry, "changed",
        G_CALLBACK(+[](GtkSearchEntry *, Search *s) { s->update(); }), &search);
    g_signal_connect(search.entry, "key-press-event", G_CALLBACK(search_key), &search);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), nullptr);
    g_signal_connect(term, "key-press-event", G_CALLBACK(shortcut), &search);
    g_signal_connect_swapped(term, "child-exited", G_CALLBACK(gtk_widget_destroy), window);
    gtk_widget_show_all(window);
    gtk_widget_hide(search.bar);
    gtk_widget_grab_focus(GTK_WIDGET(term));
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
