/* ----------------------------------------------------------------------------
 * init.c
 * funtions that prepare program workflow and initialization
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
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <getopt.h>

#include <pbb.h>

#include "init.h"
#include "interface.h"
#include "taghandler.h"
#include "callbacks.h"
#include "support.h"
#include "gettext_macros.h"

extern volatile int prgexit;

int
init_powerprefs(struct basedata *base)
{
	int rc;

	if ((rc = ipc_init (LIBMODE_CLIENT, 1)) != 0) {  /* setup IPC subsystem for clients */
		if (rc == E_NOSERVER)
			print_error (_("ERROR: Server message port not found. Server isn't running.\n"));
		else if (rc == E_REGISTER)
			print_error (_("ERROR: Sending registration to server failed.\n"));
		else if (rc == E_MSGPORT)
			print_error (_("ERROR: Can't create message port for client.\n"));
		return rc;
	}

	if ((base->taglist = (struct tagitem*) malloc (TAGBUFFERLEN)) == NULL) {
		print_error (_("ERROR: Out of memory.\n"));
		return E_NOMEM;
	}
	taglist_init (base->taglist);
	base->bufferlen = TAGBUFFERLEN;
	base->strptr = (char*) base->taglist + base->bufferlen;

	base->mainwindow = create_mainwindow();  /* create & display GUI */
	gtk_widget_show (base->mainwindow);

	if ((rc = init_guicontrol (base)))
		return rc;

	gui_finetuning(base);  /* fix last screws */
	return 0;
}

int
exit_powerprefs(struct basedata *base, int rc)
{
	ipc_exit();   /* clean up IPC subsystem for clients */

	if (base->taglist)
		free (base->taglist);
	if (base->GUIControl)
		free (base->GUIControl);

	if (rc == E_INFO) rc = 0; /* E_INFO isn't a real error */
	return rc;
}

/* --- Signal Handler --- */

void
signalhandler (int signum)
{
	prgexit = 1;            /* cleanup and exit the program */
}

int
install_sighandler ()
{
	struct sigaction sa = { {signalhandler}, {{0}}, SA_RESTART, 0 };

	/* install the signal handlers */
	if (sigaction (SIGINT, &sa, NULL)) {
		print_error(_("ERROR: Can't install SIGINT handler\n"));
		return -1;
	}
	if (sigaction (SIGTERM, &sa, NULL)) {
		print_error(_("ERROR: Can't install SIGTERM handler\n"));
		return -1;
	}
	return 0;
}

int
evaluate_args(int argc, char *argv[])
{
	struct option const long_options[] = {
		  {"help", no_argument, 0, ARG_HELP},
		  {"version", no_argument, 0, ARG_VERSION},
		  {NULL, 0, NULL, 0}
	};
	char *prgname;
	int c;

	if((prgname = strrchr(argv[0],'/')) == NULL)
		prgname = argv[0];
	else prgname++;		/* ignore first slash*/
	argv[0] = prgname;

	while ((c = getopt_long (argc, argv, ARG_ALL, long_options, (int *) 0)) != EOF) {
		switch (c) {
			case ARG_VERSION:
				printf(_("%s, version %s"), PACKAGE, VERSION);
				printf(", (c) 2002 Matthias Grimm\n");
				return E_INFO;;
			case ARG_HELP:
			default:
				printf(_("%s - Preferences client for pbbuttonsd, make some options easy accessable.\n"), prgname);
				printf(_("Usage: %s [OPTION]... \n"), prgname);
				printf (_("Options:\n"
					"   -%c, --help           display this help and exit\n"
					"   -%c, --version        display version information and exit\n"),
					ARG_HELP, ARG_VERSION);
				return E_INFO;
		}
	}
	return 0;
}

int
init_guicontrol (struct basedata *base)
{
	int count, n;

	struct GTItem GT[] = {
	  /* machine / general */
	  { TAG_IDENTITY,         "ms_itext_machine",     th_showtext,   GCF_RONLY},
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
	  { TAG_BRIGHTNESS,       "vi_itext_brightness",  th_showvalue,  GCF_RONLY},
	  { TAG_FRAMEBUFFERDEVICE,"vi_entry_fbdev",       th_textentry,  0},
	  { TAG_BLANKFRAMEBUFFER, "vi_check_blankfb",     th_checkbox,   0},
	  { TAG_BRIGHTNESSUPKEY,  "vi_entry_brightupkey", th_keyentry,   0},
	  { TAG_BRIGHTNESSUPMOD,  "vi_entry_brightupkey", th_modentry,   0},
	  { TAG_BRIGHTNESSDOWNKEY,"vi_entry_brightdnkey", th_keyentry,   0},
	  { TAG_BRIGHTNESSDOWNMOD,"vi_entry_brightdnkey", th_modentry,   0},
	  { TAG_FADINGSPEED,      "vi_spin_fadespeed",    th_spinbutton, 0},
	  /* power / commands */
	  { TAG_SCRIPTBATCRITICAL,"pv_entry_cmdbatcrit",  th_textentry,  GCF_ROOT},
	  { TAG_SCRIPTPROFCHANGED,"pv_entry_cmdchprofile",th_textentry,  GCF_ROOT},
	  { TAG_SCRIPTHDSETUP,    "pv_entry_cmdhdsetup",  th_textentry,  GCF_ROOT},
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
	  { TAG_CURRENTBWL,       "pv_itext_warnlevel",   th_showvalue,  GCF_RONLY},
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
	  { TAG_VERSION,           "ab_itext_sversion",   th_showtext,   GCF_RONLY},
	  /* misc operations through flags*/
	  { 0,                     "pvbox14",             th_dummy,      GCF_ROOT},
	  { 0,                     "pvbox15",             th_dummy,      GCF_ROOT},
	  { 0,                     "pvbox16",             th_dummy,      GCF_ROOT}
	};

	count = sizeof(GT) / sizeof(struct GTItem);
	if ((base->GUIControl = (struct GUIControlItem*) malloc (count*sizeof(struct GUIControlItem))) == NULL) {
		print_error (_("ERROR: Out of memory.\n"));
		return E_NOMEM;
	}

	base->GUIControlCount = count;
	for (n=0; n < count; n++) {
		base->GUIControl[n].tag     = GT[n].tag;
		base->GUIControl[n].widget  = lookup_widget(base->mainwindow, GT[n].widgetname);
		base->GUIControl[n].handler = GT[n].handler;
		base->GUIControl[n].flags   = GT[n].flags;
	}
	return 0;
}

void
gui_finetuning (struct basedata *base)
{
	GtkWidget *widget;
	gchar *text;
	int n;

	/* adjust GUI if user is authorized */
	if (geteuid() != 0) {
		for (n=0; n < base->GUIControlCount; n++)
			if (base->GUIControl[n].flags & GCF_ROOT)
				gtk_widget_set_sensitive (base->GUIControl[n].widget, FALSE);

		if ((widget = lookup_widget(base->mainwindow, "main_btn_save")))
			gtk_widget_set_sensitive (widget, FALSE);
	}
    /* workarounds for glade-2 bugs */
	if ((widget = lookup_widget(base->mainwindow, "ablab4")))
		gtk_label_set_justify (GTK_LABEL(widget), GTK_JUSTIFY_CENTER);

    /* update version label */
	if ((widget = lookup_widget(base->mainwindow, "label_version"))) {
		text = g_strdup_printf("PowerPrefs v%s", VERSION);
		gtk_label_set_text(GTK_LABEL(widget), text);
		g_free(text);
	}

	/* install signal handler which glade-2 is not able to */
	if ((widget = lookup_widget(base->mainwindow, "pv_check_sleep")))
		g_signal_connect (widget, "toggled", G_CALLBACK (cb_update_profile), (gpointer) 0);
	if ((widget = lookup_widget(base->mainwindow, "pv_check_dim")))
		g_signal_connect (widget, "toggled", G_CALLBACK (cb_update_profile), (gpointer) 1);
	if ((widget = lookup_widget(base->mainwindow, "pv_check_blank")))
		g_signal_connect (widget, "toggled", G_CALLBACK (cb_update_profile), (gpointer) 2);
	if ((widget = lookup_widget(base->mainwindow, "pv_spin_sleeptime")))
		g_signal_connect (widget, "value_changed", G_CALLBACK (cb_update_profile), (gpointer) 3);
	if ((widget = lookup_widget(base->mainwindow, "pv_spin_dimtime")))
		g_signal_connect (widget, "value_changed", G_CALLBACK (cb_update_profile), (gpointer) 4);
	if ((widget = lookup_widget(base->mainwindow, "pv_spin_hdofftime")))
		g_signal_connect (widget, "value_changed", G_CALLBACK (cb_update_profile), (gpointer) 5);

	if ((widget = lookup_widget(base->mainwindow, "main_btn_apply")))
		g_signal_connect (widget, "clicked", G_CALLBACK (cb_apply_clicked), (gpointer) base);
	if ((widget = lookup_widget(base->mainwindow, "main_btn_save")))
		g_signal_connect (widget, "clicked", G_CALLBACK (cb_save_clicked), (gpointer) base);
	if ((widget = lookup_widget(base->mainwindow, "main_btn_reset")))
		g_signal_connect (widget, "clicked", G_CALLBACK (cb_reset_clicked), (gpointer) base);

  }
