/* ----------------------------------------------------------------------------
 * interface.c
 * funtions to build the GTK GUI made by glade
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>

#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"

GtkWidget*
create_pprefswindow (struct init *md)
{
  GtkWidget *pprefswindow;
  GtkWidget *table1;
  GtkWidget *notebook1;
  GtkWidget *tab_trackpad;
  GtkWidget *vbox2;
  GSList *tpmode_group = NULL;
  GtkWidget *radio_notap;
  GtkWidget *radio_tap;
  GtkWidget *radio_drag;
  GtkWidget *radio_lock;
  GtkWidget *tabgfx_tpad;
  GtkWidget *tab_keyboard;
  GtkWidget *vbox6;
  GtkWidget *check_fnset;
  GtkWidget *tabgfx_kbd;
  GtkWidget *tab_pbbuttonsd;
  GtkWidget *vbox5;
  GtkWidget *check_nosleep;
  GtkWidget *check_nodim;
  GtkWidget *check_scrblank;
  GtkWidget *check_ejectdelay;
  GtkWidget *check_snoozedelay;
  GtkWidget *check_mixerdelay;
  GtkWidget *button_sleep;
  GtkWidget *button_savecfg;
  GtkWidget *tabgfx_pbb;
  GtkWidget *tab_auvideo;
  GtkWidget *vbox7;
  GtkWidget *scalelab_volume;
  GtkWidget *scale_brighness;
  GtkWidget *tbutton_mute;
  GtkWidget *vbox8;
  GtkWidget *scalelab_brightness;
  GtkWidget *scale_volume;
  GtkWidget *tabgfx_auvideo;
  GtkWidget *tab_about;
  GtkWidget *about_name;
  GtkWidget *about_text;
  GtkWidget *tabgfx_about;

  /* ----- added ----- */
  GtkObject *adj_brightness;
  GtkObject *adj_volume;

  adj_brightness = gtk_adjustment_new (0, 0, 16, 1, 1, 1);
  gtk_signal_connect (GTK_OBJECT(adj_brightness), "value_changed",
                    GTK_SIGNAL_FUNC(pprefs_brightness_changed), md);
  adj_volume = gtk_adjustment_new (0, 0, 110, 1, 10, 10);
  gtk_signal_connect (GTK_OBJECT(adj_volume), "value_changed",
                    GTK_SIGNAL_FUNC(pprefs_volume_changed), md);
  /* -------------------- */

  pprefswindow = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  gtk_object_set_data (GTK_OBJECT (pprefswindow), "pprefswindow", pprefswindow);
  gtk_window_set_title (GTK_WINDOW (pprefswindow), _("PowerPrefs"));

  table1 = gtk_table_new (1, 1, FALSE);
  gtk_widget_ref (table1);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "table1", table1,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (table1);
  gtk_container_add (GTK_CONTAINER (pprefswindow), table1);

  notebook1 = gtk_notebook_new ();
  gtk_widget_ref (notebook1);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "notebook1", notebook1,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (notebook1);
  gtk_table_attach (GTK_TABLE (table1), notebook1, 0, 1, 0, 1,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL), 0, 0);
  gtk_notebook_set_show_border (GTK_NOTEBOOK (notebook1), FALSE);
  gtk_notebook_set_tab_pos (GTK_NOTEBOOK (notebook1), GTK_POS_LEFT);
  gtk_notebook_set_scrollable (GTK_NOTEBOOK (notebook1), TRUE);

  tab_trackpad = gtk_table_new (1, 1, FALSE);
  gtk_widget_ref (tab_trackpad);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_trackpad", tab_trackpad,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_trackpad);
  gtk_container_add (GTK_CONTAINER (notebook1), tab_trackpad);
  gtk_container_set_border_width (GTK_CONTAINER (tab_trackpad), 3);

  vbox2 = gtk_vbox_new (FALSE, 0);
  gtk_widget_ref (vbox2);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "vbox2", vbox2,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (vbox2);
  gtk_table_attach (GTK_TABLE (tab_trackpad), vbox2, 0, 1, 0, 1,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL), 0, 0);

  radio_notap = gtk_radio_button_new_with_label (tpmode_group, _("notap"));
  tpmode_group = gtk_radio_button_group (GTK_RADIO_BUTTON (radio_notap));
  gtk_widget_ref (radio_notap);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "radio_notap", radio_notap,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (radio_notap);
  gtk_box_pack_start (GTK_BOX (vbox2), radio_notap, FALSE, FALSE, 0);
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (radio_notap), TRUE);

  radio_tap = gtk_radio_button_new_with_label (tpmode_group, _("tap"));
  tpmode_group = gtk_radio_button_group (GTK_RADIO_BUTTON (radio_tap));
  gtk_widget_ref (radio_tap);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "radio_tap", radio_tap,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (radio_tap);
  gtk_box_pack_start (GTK_BOX (vbox2), radio_tap, FALSE, FALSE, 0);

  radio_drag = gtk_radio_button_new_with_label (tpmode_group, _("drag mode"));
  tpmode_group = gtk_radio_button_group (GTK_RADIO_BUTTON (radio_drag));
  gtk_widget_ref (radio_drag);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "radio_drag", radio_drag,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (radio_drag);
  gtk_box_pack_start (GTK_BOX (vbox2), radio_drag, FALSE, FALSE, 0);

  radio_lock = gtk_radio_button_new_with_label (tpmode_group, _("lock mode"));
  tpmode_group = gtk_radio_button_group (GTK_RADIO_BUTTON (radio_lock));
  gtk_widget_ref (radio_lock);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "radio_lock", radio_lock,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (radio_lock);
  gtk_box_pack_start (GTK_BOX (vbox2), radio_lock, FALSE, FALSE, 0);

  tabgfx_tpad = create_pixmap (pprefswindow, "pp_tpad.xpm");
  gtk_widget_ref (tabgfx_tpad);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tabgfx_tpad", tabgfx_tpad,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tabgfx_tpad);
  gtk_notebook_set_tab_label (GTK_NOTEBOOK (notebook1), gtk_notebook_get_nth_page (GTK_NOTEBOOK (notebook1), 0), tabgfx_tpad);
  gtk_widget_set_sensitive (tabgfx_tpad, FALSE);
  gtk_pixmap_set_build_insensitive (GTK_PIXMAP (tabgfx_tpad), FALSE);

  tab_keyboard = gtk_table_new (1, 1, FALSE);
  gtk_widget_ref (tab_keyboard);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_keyboard", tab_keyboard,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_keyboard);
  gtk_container_add (GTK_CONTAINER (notebook1), tab_keyboard);
  gtk_container_set_border_width (GTK_CONTAINER (tab_keyboard), 3);

  vbox6 = gtk_vbox_new (FALSE, 0);
  gtk_widget_ref (vbox6);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "vbox6", vbox6,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (vbox6);
  gtk_table_attach (GTK_TABLE (tab_keyboard), vbox6, 0, 1, 0, 1,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL), 0, 0);

  check_fnset = gtk_check_button_new_with_label (_("function keys need fn modifier"));
  gtk_widget_ref (check_fnset);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_fnset", check_fnset,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_fnset);
  gtk_box_pack_start (GTK_BOX (vbox6), check_fnset, FALSE, FALSE, 0);

  tabgfx_kbd = create_pixmap (pprefswindow, "pp_kbd.xpm");
  gtk_widget_ref (tabgfx_kbd);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tabgfx_kbd", tabgfx_kbd,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tabgfx_kbd);
  gtk_notebook_set_tab_label (GTK_NOTEBOOK (notebook1), gtk_notebook_get_nth_page (GTK_NOTEBOOK (notebook1), 1), tabgfx_kbd);
  gtk_widget_set_sensitive (tabgfx_kbd, FALSE);
  gtk_pixmap_set_build_insensitive (GTK_PIXMAP (tabgfx_kbd), FALSE);

  tab_pbbuttonsd = gtk_table_new (3, 1, FALSE);
  gtk_widget_ref (tab_pbbuttonsd);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_pbbuttonsd", tab_pbbuttonsd,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_pbbuttonsd);
  gtk_container_add (GTK_CONTAINER (notebook1), tab_pbbuttonsd);
  gtk_container_set_border_width (GTK_CONTAINER (tab_pbbuttonsd), 3);

  vbox5 = gtk_vbox_new (FALSE, 0);
  gtk_widget_ref (vbox5);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "vbox5", vbox5,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (vbox5);
  gtk_table_attach (GTK_TABLE (tab_pbbuttonsd), vbox5, 0, 1, 0, 1,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL), 0, 0);

  check_nosleep = gtk_check_button_new_with_label (_("sleep allowed if idle"));
  gtk_widget_ref (check_nosleep);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_nosleep", check_nosleep,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_nosleep);
  gtk_box_pack_start (GTK_BOX (vbox5), check_nosleep, FALSE, FALSE, 0);
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (check_nosleep), TRUE);

  check_nodim = gtk_check_button_new_with_label (_("display dim allowed if idle"));
  gtk_widget_ref (check_nodim);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_nodim", check_nodim,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_nodim);
  gtk_box_pack_start (GTK_BOX (vbox5), check_nodim, FALSE, FALSE, 0);
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (check_nodim), TRUE);

  check_scrblank = gtk_check_button_new_with_label (_("blank screen instead of sleep"));
  gtk_widget_ref (check_scrblank);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_scrblank", check_scrblank,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_scrblank);
  gtk_box_pack_start (GTK_BOX (vbox5), check_scrblank, FALSE, FALSE, 0);

  check_ejectdelay = gtk_check_button_new_with_label (_("delay reaction of ejectcd-key"));
  gtk_widget_ref (check_ejectdelay);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_ejectdelay", check_ejectdelay,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_ejectdelay);
  gtk_box_pack_start (GTK_BOX (vbox5), check_ejectdelay, FALSE, FALSE, 0);

  check_snoozedelay = gtk_check_button_new_with_label (_("delay reaction of snooze-key"));
  gtk_widget_ref (check_snoozedelay);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_snoozedelay", check_snoozedelay,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_snoozedelay);
  gtk_box_pack_start (GTK_BOX (vbox5), check_snoozedelay, FALSE, FALSE, 0);

  check_mixerdelay = gtk_check_button_new_with_label (_("don't initialize mixer at startup"));
  gtk_widget_ref (check_mixerdelay);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_mixerdelay", check_mixerdelay,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_mixerdelay);
  gtk_box_pack_start (GTK_BOX (vbox5), check_mixerdelay, FALSE, FALSE, 0);

  button_sleep = gtk_button_new_with_label (_("sleep"));
  gtk_widget_ref (button_sleep);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "button_sleep", button_sleep,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (button_sleep);
  gtk_table_attach (GTK_TABLE (tab_pbbuttonsd), button_sleep, 0, 1, 1, 2,
                    (GtkAttachOptions) (GTK_FILL),
                    (GtkAttachOptions) (0), 0, 0);
  gtk_container_set_border_width (GTK_CONTAINER (button_sleep), 2);

  button_savecfg = gtk_button_new_with_label (_("save config"));
  gtk_widget_ref (button_savecfg);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "button_savecfg", button_savecfg,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (button_savecfg);
  gtk_table_attach (GTK_TABLE (tab_pbbuttonsd), button_savecfg, 0, 1, 2, 3,
                    (GtkAttachOptions) (GTK_FILL),
                    (GtkAttachOptions) (0), 0, 0);
  gtk_container_set_border_width (GTK_CONTAINER (button_savecfg), 2);

  tabgfx_pbb = create_pixmap (pprefswindow, "pp_switches.xpm");
  gtk_widget_ref (tabgfx_pbb);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tabgfx_pbb", tabgfx_pbb,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tabgfx_pbb);
  gtk_notebook_set_tab_label (GTK_NOTEBOOK (notebook1), gtk_notebook_get_nth_page (GTK_NOTEBOOK (notebook1), 2), tabgfx_pbb);
  gtk_widget_set_sensitive (tabgfx_pbb, FALSE);
  gtk_pixmap_set_build_insensitive (GTK_PIXMAP (tabgfx_pbb), FALSE);

  tab_auvideo = gtk_table_new (3, 1, FALSE);
  gtk_widget_ref (tab_auvideo);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_auvideo", tab_auvideo,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_auvideo);
  gtk_container_add (GTK_CONTAINER (notebook1), tab_auvideo);

  vbox7 = gtk_vbox_new (FALSE, 5);
  gtk_widget_ref (vbox7);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "vbox7", vbox7,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (vbox7);
  gtk_table_attach (GTK_TABLE (tab_auvideo), vbox7, 0, 1, 0, 1,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL), 0, 0);
  gtk_container_set_border_width (GTK_CONTAINER (vbox7), 10);

  scalelab_volume = gtk_label_new (_("display brightness"));
  gtk_widget_ref (scalelab_volume);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "scalelab_volume", scalelab_volume,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (scalelab_volume);
  gtk_box_pack_start (GTK_BOX (vbox7), scalelab_volume, FALSE, FALSE, 0);
  gtk_label_set_justify (GTK_LABEL (scalelab_volume), GTK_JUSTIFY_LEFT);
  gtk_misc_set_alignment (GTK_MISC (scalelab_volume), 0, 0.5);

  scale_brighness = gtk_hscale_new (GTK_ADJUSTMENT (adj_brightness));
  gtk_widget_ref (scale_brighness);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "scale_brightness", scale_brighness,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (scale_brighness);
  gtk_box_pack_start (GTK_BOX (vbox7), scale_brighness, FALSE, FALSE, 0);
  gtk_scale_set_value_pos (GTK_SCALE (scale_brighness), GTK_POS_RIGHT);
  gtk_scale_set_digits (GTK_SCALE (scale_brighness), 0);

  tbutton_mute = gtk_toggle_button_new_with_label (_("mute"));
  gtk_widget_ref (tbutton_mute);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tbutton_mute", tbutton_mute,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tbutton_mute);
  gtk_table_attach (GTK_TABLE (tab_auvideo), tbutton_mute, 0, 1, 2, 3,
                    (GtkAttachOptions) (GTK_FILL),
                    (GtkAttachOptions) (0), 0, 0);
  gtk_container_set_border_width (GTK_CONTAINER (tbutton_mute), 10);

  vbox8 = gtk_vbox_new (FALSE, 5);
  gtk_widget_ref (vbox8);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "vbox8", vbox8,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (vbox8);
  gtk_table_attach (GTK_TABLE (tab_auvideo), vbox8, 0, 1, 1, 2,
                    (GtkAttachOptions) (GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND), 0, 0);
  gtk_container_set_border_width (GTK_CONTAINER (vbox8), 10);

  scalelab_brightness = gtk_label_new (_("master volume"));
  gtk_widget_ref (scalelab_brightness);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "scalelab_brightness", scalelab_brightness,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (scalelab_brightness);
  gtk_box_pack_start (GTK_BOX (vbox8), scalelab_brightness, FALSE, FALSE, 0);
  gtk_misc_set_alignment (GTK_MISC (scalelab_brightness), 0, 0.5);

  scale_volume = gtk_hscale_new (GTK_ADJUSTMENT (adj_volume));
  gtk_widget_ref (scale_volume);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "scale_volume", scale_volume,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (scale_volume);
  gtk_box_pack_start (GTK_BOX (vbox8), scale_volume, TRUE, TRUE, 0);
  gtk_scale_set_value_pos (GTK_SCALE (scale_volume), GTK_POS_RIGHT);
  gtk_scale_set_digits (GTK_SCALE (scale_volume), 0);

  tabgfx_auvideo = create_pixmap (pprefswindow, "pp_auvideo.xpm");
  gtk_widget_ref (tabgfx_auvideo);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tabgfx_auvideo", tabgfx_auvideo,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tabgfx_auvideo);
  gtk_notebook_set_tab_label (GTK_NOTEBOOK (notebook1), gtk_notebook_get_nth_page (GTK_NOTEBOOK (notebook1), 3), tabgfx_auvideo);
  gtk_pixmap_set_build_insensitive (GTK_PIXMAP (tabgfx_auvideo), FALSE);

  tab_about = gtk_table_new (2, 1, FALSE);
  gtk_widget_ref (tab_about);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_about", tab_about,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_about);
  gtk_container_add (GTK_CONTAINER (notebook1), tab_about);
  gtk_container_set_border_width (GTK_CONTAINER (tab_about), 10);
  gtk_table_set_row_spacings (GTK_TABLE (tab_about), 5);

  about_name = gtk_label_new (_("PowerPrefs v0.2.1"));
  gtk_widget_ref (about_name);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "about_name", about_name,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (about_name);
  gtk_table_attach (GTK_TABLE (tab_about), about_name, 0, 1, 0, 1,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (0), 0, 0);

  about_text = gtk_label_new (_("Configuration client for pbbuttonsd.\n(c) 2002 by Matthias Grimm"));
  gtk_widget_ref (about_text);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "about_text", about_text,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (about_text);
  gtk_table_attach (GTK_TABLE (tab_about), about_text, 0, 1, 1, 2,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (0), 0, 0);

  tabgfx_about = create_pixmap (pprefswindow, "pp_about.xpm");
  gtk_widget_ref (tabgfx_about);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tabgfx_about", tabgfx_about,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tabgfx_about);
  gtk_notebook_set_tab_label (GTK_NOTEBOOK (notebook1), gtk_notebook_get_nth_page (GTK_NOTEBOOK (notebook1), 4), tabgfx_about);
  gtk_widget_set_sensitive (tabgfx_about, FALSE);
  gtk_pixmap_set_build_insensitive (GTK_PIXMAP (tabgfx_about), FALSE);

  gtk_signal_connect (GTK_OBJECT (pprefswindow), "delete_event",
                      GTK_SIGNAL_FUNC (gtk_main_quit),
                      NULL);
  gtk_signal_connect (GTK_OBJECT (radio_notap), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_tpmode_notap),
                      md);
  gtk_signal_connect (GTK_OBJECT (radio_tap), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_tpmode_tap),
                      md);
  gtk_signal_connect (GTK_OBJECT (radio_drag), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_tpmode_drag),
                      md);
  gtk_signal_connect (GTK_OBJECT (radio_lock), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_tpmode_lock),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_fnset), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_kbdmode_toogled),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_nosleep), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_nosleep_toggled),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_nodim), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_nodim_toggled),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_scrblank), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_scrblank_toggled),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_ejectdelay), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_ejectdelay_toggled),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_snoozedelay), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_snoozedelay_toggled),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_mixerdelay), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_mixerdelay_toggled),
                      md);
  gtk_signal_connect (GTK_OBJECT (button_sleep), "pressed",
                      GTK_SIGNAL_FUNC (pprefs_gosleep),
                      md);
  gtk_signal_connect (GTK_OBJECT (button_savecfg), "pressed",
                      GTK_SIGNAL_FUNC (pprefs_save_config),
                      md);
  gtk_signal_connect (GTK_OBJECT (tbutton_mute), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_mute_toggled),
                      md);
  return pprefswindow;
}

