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
#include <string.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <linux/input.h>

#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>

#include <pbb.h>

#include "gtkpbinit.h"
#include "gtkinterface.h"
#include "support.h"
#include "audio.h"
#include "gettext_macros.h"

extern volatile int prgexit;

gint timeout_callback(gpointer data)
{
	struct init *md = (struct init *) data;
	char *msgbuffer[100];
	struct tagitem *taglist;
	int popup;
	long arg = 0;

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
		case WARNING:
			md->timeout = POPTO(TIMEOUT_LEVER);    /* timer reset */
			if ((taglist = find_tagitem(msg->taglist, TAG_BRIGHTNESS))) {
				popup = POPUP_BRIGHTNESS;
#ifdef HAVE_SOUND
				trigger_beep(&md->dsp, md->themedata->warnsound);
#endif
			} else if ((taglist = find_tagitem(msg->taglist, TAG_VOLUME))) {
				if (taglist->data != -1) {
					popup = POPUP_VOLUME;
#ifdef HAVE_SOUND
					trigger_beep(&md->dsp, md->themedata->volsound);
#endif
				} else {
					popup = POPUP_NOAUDIO;
					md->timeout = POPTO(TIMEOUT_NOTICE);    /* timer reset */
				}
			} else if ((taglist = find_tagitem(msg->taglist, TAG_MUTE))) {
				if (taglist->data != -1) {
					popup = POPUP_MUTE;
				} else {
					popup = POPUP_NOAUDIO;
					md->timeout = POPTO(TIMEOUT_NOTICE);    /* timer reset */
				}
			} else if ((taglist = find_tagitem(msg->taglist, TAG_TPMODE))) {
				popup = POPUP_MOUSE;
			} else if ((taglist = find_tagitem(msg->taglist, TAG_CURRENTBWL))) {
				popup = POPUP_BATTERY;
				md->timeout = POPTO(TIMEOUT_WARNING);    /* timer reset */
#ifdef HAVE_SOUND
				trigger_beep(&md->dsp, md->themedata->warnsound);
#endif
			} else if ((taglist = find_tagitem(msg->taglist, TAG_SLEEPINSECONDS))) {
				popup = POPUP_SLEEP;
				md->timeout = POPTO(taglist->data ? TIMEOUT_MIN : TIMEOUT_NOTICE);
			}
			break;
		}

		/* hide window if visible and popup is going to be changed */
		if (md->popopen != -1 && md->popopen != popup) {
			gtk_widget_hide(md->window);
			md->popopen = -1;
		}

		if (taglist->tag == (TAG_CURRENTBWL))
			arg = tagfind (msg->taglist, TAG_TIMEREMAINING, -1);

		md->themedata->layout_update(md->themedata, popup, taglist->data, arg);

		if (md->popopen == -1)     /* show new popup */
			gtk_widget_show_all (md->window);
		md->popopen = popup;
	}

	if (md->popopen != -1) {       /* popup window open ? */
		if (md->timeout) {
			md->timeout--;
		} else {
			gtk_widget_hide(md->window);
			md->popopen = -1;
		}
	}
	return TRUE;    /* keep timeout always running */
}

GtkWidget*
popup_create_window (struct theme *td)
{
	GtkWidget	*window;
	GdkPixbuf	*bgpixbuf, *bgscreen, *bgcomposite;
	GdkPixmap	*bgpixmap;
	GdkBitmap	*bgmask;
	gint		WinPosX, WinPosY, WinWidth, WinHeight;
	int			err;

	if ((window = gtk_window_new (GTK_WINDOW_POPUP))) {
		gtk_window_set_position (GTK_WINDOW (window), GTK_WIN_POS_CENTER);
		gtk_window_set_decorated (GTK_WINDOW (window), FALSE);
		gtk_window_set_policy (GTK_WINDOW (window), FALSE, FALSE, FALSE);
		gtk_widget_set_app_paintable(GTK_WIDGET(window), TRUE);
		gtk_widget_realize(GTK_WIDGET(window));

		if ((td->bgtype == BGTYPE_IMAGE) && (td->bgimage))
			if ((bgpixbuf = gtk_image_get_pixbuf (GTK_IMAGE(td->bgimage)))) {
				WinWidth = gdk_pixbuf_get_width (bgpixbuf);
				WinHeight = gdk_pixbuf_get_height (bgpixbuf);
				gtk_window_set_default_size(GTK_WINDOW(window), WinWidth, WinHeight);
			}

		if ((err = td->layout_attach (td, window)) != 0) {
			gtk_widget_destroy (window);
			return NULL;
		}
//		gtk_widget_show(window);

#if 0
		if ((td->bgtype == BGTYPE_IMAGE) && (td->bgimage))
			if ((bgpixbuf = gtk_image_get_pixbuf (td->bgimage))) {
				gtk_window_get_position(GTK_WINDOW(window), &WinPosX, &WinPosY);
				WinWidth = gdk_pixbuf_get_width (bgpixbuf);
				WinHeight = gdk_pixbuf_get_height (bgpixbuf);
				gtk_window_set_default_size(GTK_WINDOW(window), WinWidth, WinHeight);

				/* grab the background graphics from root window */
				bgscreen = gdk_pixbuf_get_from_drawable(NULL,
				     gdk_get_default_root_window(), gdk_colormap_get_system(),
				     WinPosX, WinPosY, 0, 0, WinWidth, WinHeight);
				/* combine the transparent background image with this graphics */
				gdk_pixbuf_composite(bgpixbuf, bgcomposite,
				     0, 0, WinWidth, WinHeight,
				     0, 0, 1, 1, GDK_INTERP_NEAREST, td->bgalpha);
				/* render the combined pixbuf to a pixmap with alpha control */
 				bgpixmap = gdk_pixmap_new(GTK_WIDGET(window)->window,
				     WinWidth, WinHeight, -1);
				gdk_pixbuf_render_to_drawable_alpha(bgcomposite, bgpixmap,
				     0, 0, 0, 0, WinWidth, WinHeight,
					 GDK_PIXBUF_ALPHA_BILEVEL, 0, GDK_RGB_DITHER_NONE, 0, 0);
				g_object_unref(bgcomposite);
				/* set the pixmap as new window background */
 				gdk_window_set_back_pixmap(GTK_WIDGET(window)->window,
				     bgpixmap, FALSE);
				g_object_unref(bgpixmap);
				/* set mask for window */
				gdk_pixbuf_render_pixmap_and_mask (bgpixbuf, NULL, &bgmask, 100);
				gdk_window_shape_combine_mask(GTK_WIDGET(window)->window,
				     bgmask, 0, 0);
				g_object_unref(bgmask);
			} else {
				td->bgtype = BGTYPE_GTK; /* fall back on error */
				g_object_unref(td->bgimage);
				td->bgimage = NULL;
			}
#endif
	}
	return window;
}
