/* SPDX-License-Identifier: GPL-3.0-or-later */
static void
theta_check (GtkButton *button, gpointer data)
{
  g_autoptr(GError) error = NULL;
  if (!g_spawn_command_line_async ("/usr/local/bin/theta-update check", &error))
    g_warning ("%s", error->message);
}

static void
cc_system_page_open_software_update (CcSystemPanel *self)
{
  AdwDialog *dialog = adw_dialog_new ();
  GtkWidget *view = adw_toolbar_view_new ();
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 20);
  GtkWidget *group = adw_preferences_group_new ();
  GtkWidget *toggle = adw_switch_row_new ();
  GtkWidget *icon = gtk_image_new_from_icon_name ("software-update-available-symbolic");
  GtkWidget *title = gtk_label_new ("Theta Linux");
  GtkWidget *status = gtk_label_new (g_file_test ("/etc/theta/channel", G_FILE_TEST_IS_REGULAR)
      ? "Стабильный канал · x86_64" : "Предварительная сборка · Канал пока не подключён");
  GtkWidget *check = gtk_button_new_with_label ("Проверить обновления");
  g_autoptr(GSettings) prefs = g_settings_new ("org.theta.updates");
  adw_dialog_set_title (dialog, "Обновление системы");
  adw_dialog_set_content_width (dialog, 510);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (view), adw_header_bar_new ());
  gtk_widget_set_margin_start (box, 24);
  gtk_widget_set_margin_end (box, 24);
  gtk_widget_set_margin_bottom (box, 28);
  gtk_image_set_pixel_size (GTK_IMAGE (icon), 72);
  gtk_widget_add_css_class (icon, "accent");
  gtk_widget_add_css_class (title, "title-1");
  gtk_widget_add_css_class (status, "dim-label");
  gtk_label_set_wrap (GTK_LABEL (status), TRUE);
  gtk_label_set_justify (GTK_LABEL (status), GTK_JUSTIFY_CENTER);
  gtk_widget_set_halign (check, GTK_ALIGN_CENTER);
  gtk_widget_add_css_class (check, "suggested-action");
  gtk_widget_add_css_class (check, "pill");
  g_signal_connect (check, "clicked", G_CALLBACK (theta_check), NULL);
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (toggle), "Автоматические обновления");
  adw_action_row_set_subtitle (ADW_ACTION_ROW (toggle), "Ежедневная проверка. Установка только с вашего согласия.");
  g_settings_bind (prefs, "automatic", toggle, "active", G_SETTINGS_BIND_DEFAULT);
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), toggle);
  gtk_box_append (GTK_BOX (box), icon);
  gtk_box_append (GTK_BOX (box), title);
  gtk_box_append (GTK_BOX (box), status);
  gtk_box_append (GTK_BOX (box), check);
  gtk_box_append (GTK_BOX (box), group);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (view), box);
  adw_dialog_set_child (dialog, view);
  adw_dialog_present (dialog, GTK_WIDGET (self));
}
