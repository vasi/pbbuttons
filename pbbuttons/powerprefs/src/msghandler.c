/* ----------------------------------------------------------------------------
 * msghandler.c
 * code to receive messages from the server.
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

#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>

#include <pbb.h>

#include "init.h"
#include "msghandler.h"
#include "taghandler.h"
#include "callbacks.h"
#include "support.h"

extern volatile int prgexit;

static struct atabitem atab[] = {
	/* machine / general */
	{ TAG_IDENTITY,         "ms_itext_machine",     th_showtext,   ATABF_RONLY},
	{ TAG_PMUDEVICE,        "ms_entry_pmudev",      th_textentry,  0},
	{ TAG_ADBDEVICE,        "ms_entry_adbdev",      th_textentry,  0},
	{ TAG_REPLACEPMUD,      "ms_check_replacepmud", th_checkbox,   0},
	/* machine / inputs */
	{ TAG_TPMODE,           "ms_radio_trackpad",    th_radiobutton,0},
	{ TAG_KBDMODE,          "ms_radio_keyboard",    th_radiobutton,0},
	{ TAG_TPMODEUPKEY,      "ms_entry_tpkeyup",     th_keyentry,   0},
	{ TAG_TPMODEUPMOD,      "ms_entry_tpkeyup",     th_modentry,   0},
	{ TAG_TPMODEDOWNKEY,    "ms_entry_tpkeydn",     th_keyentry,   0},
	{ TAG_TPMODEDOWNMOD,    "ms_entry_tpkeydn",     th_modentry,   0},
	/* cdrom / general */
	{ TAG_CDROMDEVICE,      "dr_entry_cdromdev",    th_textentry,  0},
	{ TAG_EJECTCDKEYDELAY,  "dr_check_ejectcddelay",th_checkbox,   0},
	{ TAG_EJECTCDKEY,       "dr_entry_ejectcdkey",  th_keyentry,   0},
	{ TAG_EJECTCDMOD,       "dr_entry_ejectcdkey",  th_modentry,   0},
	/* audio / general */
	{ TAG_MIXERDEVICE,      "au_entry_mixerdev",    th_textentry,  0},
	{ TAG_MIXERCHANNELS,    "au_entry_channels",    th_textentry,  0},
	{ TAG_MIXERINITDELAY,   "au_check_delaymixer",  th_checkbox,   0},
	{ TAG_VOLUMEUPKEY,      "au_entry_volupkey",    th_keyentry,   0},
	{ TAG_VOLUMEUPMOD,      "au_entry_volupkey",    th_modentry,   0},
	{ TAG_VOLUMEDOWNKEY,    "au_entry_voldnkey",    th_keyentry,   0},
	{ TAG_VOLUMEDOWNMOD,    "au_entry_voldnkey",    th_modentry,   0},
	{ TAG_MUTEKEY,          "au_entry_mutekey",     th_keyentry,   0},
	{ TAG_MUTEMOD,          "au_entry_mutekey",     th_modentry,   0},
	/* video / general */
	{ TAG_BRIGHTNESS,       "vi_itext_brightness",  th_showvalue,  ATABF_RONLY},
	{ TAG_FRAMEBUFFERDEVICE,"vi_entry_fbdev",       th_textentry,  0},
	{ TAG_BLANKFRAMEBUFFER, "vi_check_blankfb",     th_checkbox,   0},
	{ TAG_BRIGHTNESSUPKEY,  "vi_entry_brightupkey", th_keyentry,   0},
	{ TAG_BRIGHTNESSUPMOD,  "vi_entry_brightupkey", th_modentry,   0},
	{ TAG_BRIGHTNESSDOWNKEY,"vi_entry_brightdnkey", th_keyentry,   0},
	{ TAG_BRIGHTNESSDOWNMOD,"vi_entry_brightdnkey", th_modentry,   0},
	/* power / commands */
	{ TAG_SCRIPTBATCRITICAL,"pv_entry_cmdbatcrit",  th_textentry,  ATABF_ROOT},
	{ TAG_SCRIPTPROFCHANGED,"pv_entry_cmdchprofile",th_textentry,  ATABF_ROOT},
	{ TAG_SCRIPTHDSETUP,    "pv_entry_cmdhdsetup",  th_textentry,  ATABF_ROOT},
	/* power / sleeplocks */
	{ TAG_CPULOADSLEEPLOCK, "pv_check_cpulock",     th_checkbox,   0},
	{ TAG_CPULOADMIN,       "pv_spin_cpulockload",  th_spinbutton, 0},
	{ TAG_CPULOADPERIOD,    "pv_spin_cpulocksec",   th_spinbutton, 0},
	{ TAG_NETLOADSLEEPLOCK, "pv_check_netlock",     th_checkbox,   0},
	{ TAG_NETLOADMIN,       "pv_spin_netlockload",  th_spinbutton, 0},
	{ TAG_NETLOADPERIOD,    "pv_spin_netlocksec",   th_spinbutton, 0},
	{ TAG_NETLOADDEV,       "pv_entry_netlockdev",  th_textentry,  0},
	/* power / emergency action */
	{ TAG_EMERGENCYACTION,  "pv_radio_ema",         th_radiobutton,0},
	{ TAG_SLEEPKEYDELAY,    "pv_check_sleepdelay",  th_checkbox,   0},
	{ TAG_SLEEPKEY,         "pv_entry_sleepkey",    th_keyentry,   0},
	{ TAG_SLEEPMOD,         "pv_entry_sleepkey",    th_modentry,   0},
	/* power / battery */
	{ TAG_CURRENTBWL,       "pv_itext_warnlevel",   th_showvalue,  ATABF_RONLY},
	{ TAG_BWLFIRST,         "pv_spin_firstbwl",     th_spinbutton, 0},
	{ TAG_BWLSECOND,        "pv_spin_secondbwl",    th_spinbutton, 0},
	{ TAG_BWLLAST,          "pv_spin_lastbwl",      th_spinbutton, 0},
	/* power / profiles */
	{ TAG_ONACSLEEP,        "pv_combo_profile",     th_profile,    0},
	{ TAG_ONACDIM,          "pv_combo_profile",     th_profile,    0},
	{ TAG_ONACBLANK,        "pv_combo_profile",     th_profile,    0},
	{ TAG_ONACTIMESLEEP,    "pv_combo_profile",     th_profile,    0},
	{ TAG_ONACTIMEDIM,      "pv_combo_profile",     th_profile,    0},
	{ TAG_ONACTIMEHDOFF,    "pv_combo_profile",     th_profile,    0},
	{ TAG_ONBATTERYSLEEP,   "pv_combo_profile",     th_profile,    0},
	{ TAG_ONBATTERYDIM,     "pv_combo_profile",     th_profile,    0},
	{ TAG_ONBATTERYBLANK,    "pv_combo_profile",    th_profile,    0},
	{ TAG_ONBATTERYTIMESLEEP,"pv_combo_profile",    th_profile,    0},
	{ TAG_ONBATTERYTIMEDIM,  "pv_combo_profile",    th_profile,    0},
	{ TAG_ONBATTERYTIMEHDOFF,"pv_combo_profile",    th_profile,    0},
	/* about */
	{ TAG_VERSION,           "ab_itext_sversion",   th_showtext,   ATABF_RONLY},
	/* misc operations through flags*/
	{ 0,                     "pvbox14",             th_dummy,  ATABF_ROOT},
	{ 0,                     "pvbox15",             th_dummy,  ATABF_ROOT},
	{ 0,                     "pvbox16",             th_dummy,  ATABF_ROOT}
};

void
configure_gui (GtkWidget *window)
{
	GtkWidget *widget;
	int n;

	if (geteuid() != 0) {
		for (n=0; n < sizeof(atab) / sizeof(struct atabitem); n++)
			if (atab[n].flags & ATABF_ROOT)
				if ((widget = lookup_widget(window, atab[n].widgetname)))
					gtk_widget_set_sensitive (widget, FALSE);

		if ((widget = lookup_widget(window, "main_btn_save")))
			gtk_widget_set_sensitive (widget, FALSE);
	}
    /* workarounds for glade-2 bugs or uncomfortability */
	if ((widget = lookup_widget(window, "ablab4")))
		gtk_label_set_justify (GTK_LABEL(widget), GTK_JUSTIFY_CENTER);
	if ((widget = lookup_widget(window, "pv_check_sleep")))
		g_signal_connect (widget, "toggled", G_CALLBACK (cb_update_profile), (gpointer) 0);
	if ((widget = lookup_widget(window, "pv_check_dim")))
		g_signal_connect (widget, "toggled", G_CALLBACK (cb_update_profile), (gpointer) 1);
	if ((widget = lookup_widget(window, "pv_check_blank")))
		g_signal_connect (widget, "toggled", G_CALLBACK (cb_update_profile), (gpointer) 2);
	if ((widget = lookup_widget(window, "pv_spin_sleeptime")))
		g_signal_connect (widget, "value_changed", G_CALLBACK (cb_update_profile), (gpointer) 3);
	if ((widget = lookup_widget(window, "pv_spin_dimtime")))
		g_signal_connect (widget, "value_changed", G_CALLBACK (cb_update_profile), (gpointer) 4);
	if ((widget = lookup_widget(window, "pv_spin_hdofftime")))
		g_signal_connect (widget, "value_changed", G_CALLBACK (cb_update_profile), (gpointer) 5);
  }

void
update_gui (GtkWidget *window, long tag, long data)
{
	GtkWidget *widget;
	int n;

	for (n=0; n < sizeof(atab) / sizeof(struct atabitem); n++)
		if (atab[n].tag == tag) {
			if ((widget = lookup_widget(window, atab[n].widgetname)))
				(void) atab[n].handler (THMODE_SET, atab[n].tag, window, widget, data);
			break;
		}
}

void
get_configuration ()
{
	int n;

	for (n=(sizeof(atab) / sizeof(struct atabitem) - 1); n >= 0; n--)
		if (atab[n].tag != 0)
			singletag_to_server (READVALUE, atab[n].tag, 0);
}

void
set_configuration (GtkWidget *window)
{
	GtkWidget *widget;
	int n;
	long val;

	for (n=(sizeof(atab) / sizeof(struct atabitem) - 1); n >= 0; n--)
		if ((widget = lookup_widget(window, atab[n].widgetname))
	 		  && !(atab[n].flags & ATABF_RONLY)
			  && GTK_WIDGET_SENSITIVE(widget)
			  && atab[n].tag != 0) {
			val = atab[n].handler (THMODE_GET, atab[n].tag, window, widget, 0);
			singletag_to_server (CHANGEVALUE, atab[n].tag, val);
		}
}

gint timeout_callback(gpointer data)
{
	struct init *md = (struct init *) data;
	char *msgbuffer[100];
	struct tagitem *taglist;

	struct pbbmessage *msg = (struct pbbmessage *) msgbuffer;

	if (prgexit == 1) {
		gtk_main_quit();
		return FALSE;		/* fini */
	}

	if ((ipc_receive (msgbuffer, sizeof(msgbuffer))) == 0) {
		switch (msg->action) {
		case REGFAILED:
			print_error (_("ERROR: Can't register client at server.\n"));
			gtk_main_quit();
			break;
		case CLIENTEXIT:
			gtk_main_quit();
			break;
		case CHANGEVALUE:
			taglist = msg->taglist;
			while (taglist->tag != TAG_END) {
				update_gui (md->window, taglist->tag, taglist->data);
				taglist++;
			}
		}
	}
	return TRUE;    /* keep timeout always running */
}
