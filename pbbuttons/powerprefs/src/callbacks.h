#ifndef INCLUDE_CALLBACKS_H
#define INCLUDE_CALLBACKS_H
/* ----------------------------------------------------------------------------
 * callbacks.h
 * prototypes and definitions for callbacks.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <gtk/gtk.h>
#include "init.h"

#define TPMODE_NOTAP	0
#define TPMODE_TAP		1
#define TPMODE_DRAG		2
#define TPMODE_LOCK		3

#define CMD_TRACKPAD	1
#define CMD_KEYBOARD	2
#define CMD_PBBCONFIG	3
#define CMD_SAVECONFIG	4
#define CMD_GOTOSLEEP	5
#define CMD_BRIGHTNESS	6
#define CMD_VOLUME		7
#define CMD_MUTE		8

/* prototypes */
int get_togglebutton_status (GtkToggleButton *togglebutton);
void cmd_to_pbbuttonsd (struct init *md, int cmd);
void set_trackpad_mode (struct init *md, GtkToggleButton *togglebutton, int mode);
void pprefs_tpmode_notap (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_tpmode_tap (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_tpmode_drag (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_tpmode_lock (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_kbdmode_toogled (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_nosleep_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_nodim_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_scrblank_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_ejectdelay_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_snoozedelay_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_mixerdelay_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_save_config (GtkButton *button, gpointer user_data);
void pprefs_gosleep (GtkButton *button, gpointer user_data);
void pprefs_mute_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void pprefs_brightness_changed (GtkAdjustment *adj, gpointer user_data);
void pprefs_volume_changed (GtkAdjustment *adj, gpointer user_data);

#endif    /* INCLUDE_CALLBACKS_H */
