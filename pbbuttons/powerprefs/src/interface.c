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
  GtkWidget *notebook1;
  GtkWidget *tab_input;
  GtkWidget *frame_trackpad;
  GtkWidget *hbox1;
  GtkWidget *pixmap3;
  GtkWidget *vbox2;
  GSList *tpmode_group = NULL;
  GtkWidget *radio_notap;
  GtkWidget *radio_tap;
  GtkWidget *radio_drag;
  GtkWidget *radio_lock;
  GtkWidget *frame_keyboard;
  GtkWidget *hbox2;
  GtkWidget *pixmap4;
  GtkWidget *check_fnset;
  GtkWidget *tab_label_input;
  GtkWidget *tab_pbbuttonsd;
  GtkWidget *frame_switches;
  GtkWidget *hbox3;
  GtkWidget *pixmap_switches;
  GtkWidget *vbox4;
  GtkWidget *check_nosleep;
  GtkWidget *check_ejectdelay;
  GtkWidget *check_snoozedelay;
  GtkWidget *check_mixerdelay;
  GtkWidget *tab_label_pbbuttonsd;

  pprefswindow = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  gtk_object_set_data (GTK_OBJECT (pprefswindow), "pprefswindow", pprefswindow);
  gtk_window_set_title (GTK_WINDOW (pprefswindow), _("PowerPrefs"));

  notebook1 = gtk_notebook_new ();
  gtk_widget_ref (notebook1);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "notebook1", notebook1,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (notebook1);
  gtk_container_add (GTK_CONTAINER (pprefswindow), notebook1);

  tab_input = gtk_table_new (2, 1, FALSE);
  gtk_widget_ref (tab_input);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_input", tab_input,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_input);
  gtk_container_add (GTK_CONTAINER (notebook1), tab_input);

  frame_trackpad = gtk_frame_new (_("trackpad"));
  gtk_widget_ref (frame_trackpad);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "frame_trackpad", frame_trackpad,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (frame_trackpad);
  gtk_table_attach (GTK_TABLE (tab_input), frame_trackpad, 0, 1, 0, 1,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL), 0, 0);

  hbox1 = gtk_hbox_new (FALSE, 0);
  gtk_widget_ref (hbox1);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "hbox1", hbox1,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (hbox1);
  gtk_container_add (GTK_CONTAINER (frame_trackpad), hbox1);

  pixmap3 = create_pixmap (pprefswindow, "pp_tpad.xpm");
  gtk_widget_ref (pixmap3);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "pixmap3", pixmap3,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (pixmap3);
  gtk_box_pack_start (GTK_BOX (hbox1), pixmap3, FALSE, FALSE, 6);
  gtk_misc_set_alignment (GTK_MISC (pixmap3), 0.5, 0.1);

  vbox2 = gtk_vbox_new (FALSE, 0);
  gtk_widget_ref (vbox2);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "vbox2", vbox2,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (vbox2);
  gtk_box_pack_start (GTK_BOX (hbox1), vbox2, TRUE, TRUE, 0);

  radio_notap = gtk_radio_button_new_with_label (tpmode_group, _("notap"));
  tpmode_group = gtk_radio_button_group (GTK_RADIO_BUTTON (radio_notap));
  gtk_widget_ref (radio_notap);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "radio_notap", radio_notap,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (radio_notap);
  gtk_box_pack_start (GTK_BOX (vbox2), radio_notap, FALSE, FALSE, 0);
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (radio_notap), TRUE);

  radio_tap = gtk_radio_button_new_with_label (tpmode_group, _("tap mode"));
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

  frame_keyboard = gtk_frame_new (_("keyboard"));
  gtk_widget_ref (frame_keyboard);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "frame_keyboard", frame_keyboard,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (frame_keyboard);
  gtk_table_attach (GTK_TABLE (tab_input), frame_keyboard, 0, 1, 1, 2,
                    (GtkAttachOptions) (GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL), 0, 0);

  hbox2 = gtk_hbox_new (FALSE, 0);
  gtk_widget_ref (hbox2);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "hbox2", hbox2,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (hbox2);
  gtk_container_add (GTK_CONTAINER (frame_keyboard), hbox2);

  pixmap4 = create_pixmap (pprefswindow, "pp_kbd.xpm");
  gtk_widget_ref (pixmap4);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "pixmap4", pixmap4,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (pixmap4);
  gtk_box_pack_start (GTK_BOX (hbox2), pixmap4, FALSE, FALSE, 6);
  gtk_misc_set_padding (GTK_MISC (pixmap4), 0, 2);

  check_fnset = gtk_check_button_new_with_label (_("function keys need fn modifier"));
  gtk_widget_ref (check_fnset);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_fnset", check_fnset,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_fnset);
  gtk_box_pack_start (GTK_BOX (hbox2), check_fnset, FALSE, FALSE, 0);

  tab_label_input = gtk_label_new (_("input devices"));
  gtk_widget_ref (tab_label_input);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_label_input", tab_label_input,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_label_input);
  gtk_notebook_set_tab_label (GTK_NOTEBOOK (notebook1), gtk_notebook_get_nth_page (GTK_NOTEBOOK (notebook1), 0), tab_label_input);

  tab_pbbuttonsd = gtk_table_new (1, 1, FALSE);
  gtk_widget_ref (tab_pbbuttonsd);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_pbbuttonsd", tab_pbbuttonsd,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_pbbuttonsd);
  gtk_container_add (GTK_CONTAINER (notebook1), tab_pbbuttonsd);

  frame_switches = gtk_frame_new (_("options"));
  gtk_widget_ref (frame_switches);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "frame_switches", frame_switches,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (frame_switches);
  gtk_table_attach (GTK_TABLE (tab_pbbuttonsd), frame_switches, 0, 1, 0, 1,
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL),
                    (GtkAttachOptions) (GTK_EXPAND | GTK_FILL), 0, 0);

  hbox3 = gtk_hbox_new (FALSE, 0);
  gtk_widget_ref (hbox3);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "hbox3", hbox3,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (hbox3);
  gtk_container_add (GTK_CONTAINER (frame_switches), hbox3);

  pixmap_switches = create_pixmap (pprefswindow, "pp_switches.xpm");
  gtk_widget_ref (pixmap_switches);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "pixmap_switches", pixmap_switches,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (pixmap_switches);
  gtk_box_pack_start (GTK_BOX (hbox3), pixmap_switches, FALSE, FALSE, 6);
  gtk_misc_set_alignment (GTK_MISC (pixmap_switches), 0.5, 0.1);

  vbox4 = gtk_vbox_new (FALSE, 0);
  gtk_widget_ref (vbox4);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "vbox4", vbox4,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (vbox4);
  gtk_box_pack_start (GTK_BOX (hbox3), vbox4, TRUE, TRUE, 0);

  check_nosleep = gtk_check_button_new_with_label (_("sleep allowed if idle"));
  gtk_widget_ref (check_nosleep);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_nosleep", check_nosleep,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_nosleep);
  gtk_box_pack_start (GTK_BOX (vbox4), check_nosleep, FALSE, FALSE, 0);
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (check_nosleep), TRUE);

  check_ejectdelay = gtk_check_button_new_with_label (_("delay reaction of ejectcd-key"));
  gtk_widget_ref (check_ejectdelay);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_ejectdelay", check_ejectdelay,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_ejectdelay);
  gtk_box_pack_start (GTK_BOX (vbox4), check_ejectdelay, FALSE, FALSE, 0);

  check_snoozedelay = gtk_check_button_new_with_label (_("delay reaction of snooze-key"));
  gtk_widget_ref (check_snoozedelay);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_snoozedelay", check_snoozedelay,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_snoozedelay);
  gtk_box_pack_start (GTK_BOX (vbox4), check_snoozedelay, FALSE, FALSE, 0);

  check_mixerdelay = gtk_check_button_new_with_label (_("don't initialize mixer at startup"));
  gtk_widget_ref (check_mixerdelay);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "check_mixerdelay", check_mixerdelay,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (check_mixerdelay);
  gtk_box_pack_start (GTK_BOX (vbox4), check_mixerdelay, FALSE, FALSE, 0);

  tab_label_pbbuttonsd = gtk_label_new (_("pbbuttonsd"));
  gtk_widget_ref (tab_label_pbbuttonsd);
  gtk_object_set_data_full (GTK_OBJECT (pprefswindow), "tab_label_pbbuttonsd", tab_label_pbbuttonsd,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (tab_label_pbbuttonsd);
  gtk_notebook_set_tab_label (GTK_NOTEBOOK (notebook1), gtk_notebook_get_nth_page (GTK_NOTEBOOK (notebook1), 1), tab_label_pbbuttonsd);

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
  gtk_signal_connect (GTK_OBJECT (check_ejectdelay), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_ejectdelay_toggled),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_snoozedelay), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_snoozedelay_toggled),
                      md);
  gtk_signal_connect (GTK_OBJECT (check_mixerdelay), "toggled",
                      GTK_SIGNAL_FUNC (pprefs_mixerdelay_toggled),
                      md);

  return pprefswindow;
}

