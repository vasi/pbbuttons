/* ----------------------------------------------------------------------------
 * gtkinterface.c
 * code for GTK interface.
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
#include <stdarg.h>
#include <string.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <linux/input.h>

#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>

#include "module_cipc.h"
#include "gtkpbinit.h"
#include "gtkinterface.h"
#include "support.h"
#include "errorcodes.h"
#include "audio.h"
#include "taglist.h"
#include "tags.h"

extern int prgexit;

gint timeout_callback(gpointer data)
{
	struct init *md = (struct init *) data;
	char *msgbuffer[100];
	struct tagitem *taglist;
	int timerem;

	struct pbbmessage *msg = (struct pbbmessage *) msgbuffer;

	if (prgexit == 1) {
		gtk_main_quit();
		return FALSE;		/* fini */
	}

	if ((ipc_receive (msgbuffer, sizeof(msgbuffer))) == 0) {
		switch (msg->action) {
		case REGFAILED:
			md->err = ERR_REGISTER;
			gtk_main_quit();
			break;
		case CLIENTEXIT:
			md->err = 0;
			gtk_main_quit();
			break;
		case CHANGEVALUE:
			taglist = msg->taglist;
			while (taglist->tag != TAG_END) {
				switch (taglist->tag) {
				case TAG_BRIGHTNESS:
					if (md->flags.showbrightness == 1)
						update_interface(md, POPUP_BRIGHTNESS, taglist->data);
					break;
				case TAG_VOLUME:
					if (md->flags.showvolume == 1) {
						if (taglist->data == -1)
							update_interface(md, POPUP_NOAUDIO, 0);
						else
							update_interface(md, POPUP_SPEAKER, taglist->data);
#ifdef HAVE_SOUND
						if (md->flags.onlywarnbeep == 0)
							trigger_beep(&md->dsp);
#endif
					}
					break;
				case TAG_MUTE:
					if (md->flags.showvolume == 1) {
						if (taglist->data == -1)
							update_interface(md, POPUP_NOAUDIO, 0);
						else
							update_interface(md, POPUP_MUTE, taglist->data);
					}
					break;
				case TAG_TPMODE:
					if (md->flags.showtpmode == 1)
						update_interface(md, POPUP_TPMODE, taglist->data);
					break;
				}
				taglist++;
			}
		case WARNING:
			taglist = msg->taglist;
			while (taglist->tag != TAG_END) {
				switch (taglist->tag) {
				case TAG_CURRENTBWL:
					if (md->flags.showbatwarning == 1) {
						timerem = tagfind (msg->taglist, TAG_TIMEREMAINING, -1);
						update_interface(md, POPUP_BATLOW, taglist->data, timerem);
#ifdef HAVE_SOUND
						trigger_beep(&md->dsp);
#endif
					}
					break;
				case TAG_SLEEPINSECONDS:
					if (md->flags.showsleepwarning == 1)
						update_interface(md, POPUP_SLEEP, taglist->data);
					break;
				}
				taglist++;
			}
		}
	}

	if (md->open_popup != -1) {       /* popup window open ? */
		if (md->timeout) {
			md->timeout--;
		} else {
			gtk_widget_hide(md->popups[md->open_popup]);
			md->open_popup = -1;
		}
	}
	return TRUE;    /* keep timeout always running */
}

void update_interface(struct init *md, int popnext, ...)
{
	char *tpmodes[] = {_("notap"), _("tap"), _("drag"), _("lock")};
	GtkWidget *widget;
	char buffer[150];
	int popopen, arg0, arg1 = 0;
	va_list list;

	popopen = md->open_popup;
	if (popopen != popnext) {
		if (popopen != -1)
			gtk_widget_hide(md->popups[popopen]);
		gtk_widget_show(md->popups[popnext]);
		popopen = popnext;
	}
	md->open_popup = popopen;

	va_start(list, popnext);
	switch (popopen) {
	case POPUP_SPEAKER:
	case POPUP_BRIGHTNESS:
	case POPUP_MUTE:
		widget = lookup_widget(md->popups[popopen], "progress_bar");
		if (widget) {
			gtk_progress_set_value(GTK_PROGRESS(widget), (gfloat) va_arg(list, int));
			md->timeout = POPTO(TIMEOUT_LEVER);    /* timer reset */
		}
		break;
	case POPUP_BATLOW:
		widget = lookup_widget(md->popups[popopen], "warning_text");
		if (widget) {
			arg0 = va_arg(list, int);
			arg1 = va_arg(list, int);
			if (arg0 == 4) {
				sprintf(buffer, _("Battery critically low!\nThe system is going down now."));
				md->timeout = POPTO(TIMEOUT_WARNING);    /* timer reset */
			} else {
				if (arg1 == -1)
					sprintf(buffer, _("Battery critically low!\nUnknown time till shutdown."));
				else
					sprintf(buffer, dngettext (PACKAGE,
					     "Battery critically low!\nOnly one minute left until shutdown.",
					     "Battery low at warn level %d\nOnly %d minutes left until shutdown.", arg1), arg0, arg1);
				md->timeout = POPTO(TIMEOUT_WARNING);    /* timer reset */
			}
			gtk_label_set_text(GTK_LABEL(widget), buffer);
		}
		break;
	case POPUP_NOAUDIO:
		md->timeout = POPTO(TIMEOUT_NOTICE);    /* timer reset */
		break;
	case POPUP_SLEEP:
		widget = lookup_widget(md->popups[popopen], "warning_text");
		if (widget) {
			arg0 = va_arg(list, int);
			if (arg0 == 0) {
				sprintf(buffer, _("The Computer will sleep now."));
				md->timeout = POPTO(TIMEOUT_NOTICE);    /* timer reset */
			} else {
				sprintf(buffer, dngettext (PACKAGE,
				     "The computer is going to sleep in %d second.",
				     "The computer is going to sleep in %d seconds.", arg0), arg0);
				md->timeout = POPTO(TIMEOUT_MIN);    /* timer reset */
			}
			gtk_label_set_text(GTK_LABEL(widget), buffer);
		}
		break;
	case POPUP_TPMODE:
		widget = lookup_widget(md->popups[popopen], "warning_text");
		if (widget) {
			arg0 = va_arg(list, int) & 3;
			sprintf(buffer, _("Operating mode set to:\n%s."), tpmodes[arg0]);
			gtk_label_set_text(GTK_LABEL(widget), buffer);
			md->timeout = POPTO(TIMEOUT_LEVER);    /* timer reset */
		}
		break;
	}
	va_end(list);
}

GtkWidget* create_popup_window (char *title, char *pixmapleft, char* pixmapright, gfloat maxvalue)
{
  GtkWidget *popup_window;
  GtkWidget *popup_outerframe;
  GtkWidget *popup_innerframe;
  GtkWidget *popup_hbox;
  GtkWidget *popup_pixmap_left;
  GtkWidget *progress_vbox;
  GtkWidget *progress_tilte;
  GtkWidget *progress_bar;
  GtkWidget *popup_pixmap_right;

  popup_window = gtk_window_new (GTK_WINDOW_POPUP);
  gtk_widget_set_name (popup_window, "popup_window");
  gtk_object_set_data (GTK_OBJECT (popup_window), "popup_window", popup_window);
  gtk_window_set_position (GTK_WINDOW (popup_window), GTK_WIN_POS_CENTER);
  gtk_window_set_policy (GTK_WINDOW (popup_window), FALSE, FALSE, FALSE);

  popup_outerframe = gtk_frame_new (NULL);
  gtk_widget_set_name (popup_outerframe, "popup_outerframe");
  gtk_widget_ref (popup_outerframe);
  gtk_object_set_data_full (GTK_OBJECT (popup_window), "popup_outerframe", popup_outerframe,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (popup_outerframe);
  gtk_container_add (GTK_CONTAINER (popup_window), popup_outerframe);
  gtk_frame_set_shadow_type (GTK_FRAME (popup_outerframe), GTK_SHADOW_OUT);

  popup_innerframe = gtk_frame_new (NULL);
  gtk_widget_set_name (popup_innerframe, "popup_innerframe");
  gtk_widget_ref (popup_innerframe);
  gtk_object_set_data_full (GTK_OBJECT (popup_window), "popup_innerframe", popup_innerframe,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (popup_innerframe);
  gtk_container_add (GTK_CONTAINER (popup_outerframe), popup_innerframe);
  gtk_container_set_border_width (GTK_CONTAINER (popup_innerframe), 4);
  gtk_frame_set_shadow_type (GTK_FRAME (popup_innerframe), GTK_SHADOW_IN);

  popup_hbox = gtk_hbox_new (FALSE, 0);
  gtk_widget_set_name (popup_hbox, "popup_hbox");
  gtk_widget_ref (popup_hbox);
  gtk_object_set_data_full (GTK_OBJECT (popup_window), "popup_hbox", popup_hbox,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (popup_hbox);
  gtk_container_add (GTK_CONTAINER (popup_innerframe), popup_hbox);
  gtk_container_set_border_width (GTK_CONTAINER (popup_hbox), 10);

  popup_pixmap_left = create_pixmap (popup_window, pixmapleft);
  gtk_widget_set_name (popup_pixmap_left, "popup_pixmap_left");
  gtk_widget_ref (popup_pixmap_left);
  gtk_object_set_data_full (GTK_OBJECT (popup_window), "popup_pixmap_left", popup_pixmap_left,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (popup_pixmap_left);
  gtk_box_pack_start (GTK_BOX (popup_hbox), popup_pixmap_left, FALSE, FALSE, 0);

  progress_vbox = gtk_vbox_new (FALSE, 0);
  gtk_widget_set_name (progress_vbox, "progress_vbox");
  gtk_widget_ref (progress_vbox);
  gtk_object_set_data_full (GTK_OBJECT (popup_window), "progress_vbox", progress_vbox,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (progress_vbox);
  gtk_box_pack_start (GTK_BOX (popup_hbox), progress_vbox, TRUE, FALSE, 5);

  progress_tilte = gtk_label_new (title);
  gtk_widget_set_name (progress_tilte, "progress_tilte");
  gtk_widget_ref (progress_tilte);
  gtk_object_set_data_full (GTK_OBJECT (popup_window), "progress_tilte", progress_tilte,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (progress_tilte);
  gtk_box_pack_start (GTK_BOX (progress_vbox), progress_tilte, FALSE, FALSE, 0);
  gtk_misc_set_padding (GTK_MISC (progress_tilte), 0, 1);

  progress_bar = gtk_progress_bar_new ();
  gtk_widget_set_name (progress_bar, "progress_bar");
  gtk_widget_ref (progress_bar);
  gtk_object_set_data_full (GTK_OBJECT (popup_window), "progress_bar", progress_bar,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (progress_bar);
  gtk_box_pack_start (GTK_BOX (progress_vbox), progress_bar, FALSE, FALSE, 0);
  gtk_progress_configure (GTK_PROGRESS (progress_bar), 0, 0, maxvalue);
  gtk_progress_set_show_text (GTK_PROGRESS (progress_bar), TRUE);
  gtk_progress_set_format_string (GTK_PROGRESS (progress_bar), "%v");

  popup_pixmap_right = create_pixmap (popup_window, pixmapright);
  gtk_widget_set_name (popup_pixmap_right, "popup_pixmap_right");
  gtk_widget_ref (popup_pixmap_right);
  gtk_object_set_data_full (GTK_OBJECT (popup_window), "popup_pixmap_right", popup_pixmap_right,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (popup_pixmap_right);
  gtk_box_pack_end (GTK_BOX (popup_hbox), popup_pixmap_right, FALSE, FALSE, 0);

  return popup_window;
}

GtkWidget* create_warning_window (char *title, char *warning, char *pixmap)
{
  GtkWidget *warning_window;
  GtkWidget *warning_outerframe;
  GtkWidget *warning_innerframe;
  GtkWidget *warning_hbox;
  GtkWidget *warning_pixmap_left;
  GtkWidget *warning_vbox;
  GtkWidget *warning_title;
  GtkWidget *warning_text;
  GtkWidget *warning_pixmap_right;

  warning_window = gtk_window_new (GTK_WINDOW_POPUP);
  gtk_widget_set_name (warning_window, "warning_window");
  gtk_object_set_data (GTK_OBJECT (warning_window), "warning_window", warning_window);
  gtk_window_set_position (GTK_WINDOW (warning_window), GTK_WIN_POS_CENTER);
  gtk_window_set_policy (GTK_WINDOW (warning_window), FALSE, FALSE, FALSE);

  warning_outerframe = gtk_frame_new (NULL);
  gtk_widget_set_name (warning_outerframe, "warning_outerframe");
  gtk_widget_ref (warning_outerframe);
  gtk_object_set_data_full (GTK_OBJECT (warning_window), "warning_outerframe", warning_outerframe,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (warning_outerframe);
  gtk_container_add (GTK_CONTAINER (warning_window), warning_outerframe);
  gtk_frame_set_shadow_type (GTK_FRAME (warning_outerframe), GTK_SHADOW_OUT);

  warning_innerframe = gtk_frame_new (NULL);
  gtk_widget_set_name (warning_innerframe, "warning_innerframe");
  gtk_widget_ref (warning_innerframe);
  gtk_object_set_data_full (GTK_OBJECT (warning_window), "warning_innerframe", warning_innerframe,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (warning_innerframe);
  gtk_container_add (GTK_CONTAINER (warning_outerframe), warning_innerframe);
  gtk_container_set_border_width (GTK_CONTAINER (warning_innerframe), 4);
  gtk_frame_set_shadow_type (GTK_FRAME (warning_innerframe), GTK_SHADOW_IN);

  warning_hbox = gtk_hbox_new (FALSE, 0);
  gtk_widget_set_name (warning_hbox, "warning_hbox");
  gtk_widget_ref (warning_hbox);
  gtk_object_set_data_full (GTK_OBJECT (warning_window), "warning_hbox", warning_hbox,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (warning_hbox);
  gtk_container_add (GTK_CONTAINER (warning_innerframe), warning_hbox);
  gtk_container_set_border_width (GTK_CONTAINER (warning_hbox), 10);

  warning_pixmap_left = create_pixmap (warning_window, pixmap);
  gtk_widget_set_name (warning_pixmap_left, "warning_pixmap_left");
  gtk_widget_ref (warning_pixmap_left);
  gtk_object_set_data_full (GTK_OBJECT (warning_window), "warning_pixmap_left", warning_pixmap_left,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (warning_pixmap_left);
  gtk_box_pack_start (GTK_BOX (warning_hbox), warning_pixmap_left, FALSE, FALSE, 0);

  warning_vbox = gtk_vbox_new (FALSE, 0);
  gtk_widget_set_name (warning_vbox, "warning_vbox");
  gtk_widget_ref (warning_vbox);
  gtk_object_set_data_full (GTK_OBJECT (warning_window), "warning_vbox", warning_vbox,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (warning_vbox);
  gtk_box_pack_start (GTK_BOX (warning_hbox), warning_vbox, TRUE, FALSE, 5);

  warning_title = gtk_label_new (title);
  gtk_widget_set_name (warning_title, "warning_title");
  gtk_widget_ref (warning_title);
  gtk_object_set_data_full (GTK_OBJECT (warning_window), "warning_title", warning_title,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (warning_title);
  gtk_box_pack_start (GTK_BOX (warning_vbox), warning_title, FALSE, FALSE, 0);
  gtk_misc_set_padding (GTK_MISC (warning_title), 0, 1);

  warning_text = gtk_label_new (warning);
  gtk_widget_set_name (warning_text, "warning_text");
  gtk_widget_ref (warning_text);
  gtk_object_set_data_full (GTK_OBJECT (warning_window), "warning_text", warning_text,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (warning_text);
  gtk_box_pack_start (GTK_BOX (warning_vbox), warning_text, FALSE, FALSE, 0);

  warning_pixmap_right = create_pixmap (warning_window, pixmap);
  gtk_widget_set_name (warning_pixmap_right, "warning_pixmap_right");
  gtk_widget_ref (warning_pixmap_right);
  gtk_object_set_data_full (GTK_OBJECT (warning_window), "warning_pixmap_right", warning_pixmap_right,
                            (GtkDestroyNotify) gtk_widget_unref);
  gtk_widget_show (warning_pixmap_right);
  gtk_box_pack_end (GTK_BOX (warning_hbox), warning_pixmap_right, FALSE, FALSE, 0);

  return warning_window;
}
