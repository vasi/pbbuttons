/* ----------------------------------------------------------------------------
 * theme_macosx.c
 * functions to create the layout for the MacOSX theme.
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

#include <gtk/gtk.h>

#include "gettext_macros.h"
#include "themes.h"

struct layout_macosx {
	GtkWidget	*brightness_pixmap;
	GtkWidget	*brightness_pbarempty_pixmap;
	GtkWidget	*brightness_pbarfull_pixmap;
	int			brightness_pbarstep;
	GtkWidget	*volume_pixmap;
	GtkWidget	*mute_pixmap;
	GtkWidget	*volume_pbarempty_pixmap;
	GtkWidget	*volume_pbarfull_pixmap;
	int			volume_pbarstep;
	GtkWidget	*mouse_pixmap;
	GtkWidget	*mouse_tp0_pixmap;
	GtkWidget	*mouse_tp1_pixmap;
	GtkWidget	*mouse_tp2_pixmap;
	GtkWidget	*mouse_tp3_pixmap;
	GtkWidget	*battery_pixmap;
	GtkWidget	*sleep_pixmap;
	GtkWidget	*sleep_pbarempty_pixmap;
	GtkWidget	*sleep_pbarfull_pixmap;
	int			sleep_pbarstep;
};

int
layout_macosx_init (struct theme *td)
{
	int err;
	static struct layout_macosx te;
	struct themeoption themedef[] = {
		{BRIGHTNESS, "image",     theme_image, &te.brightness_pixmap},
		{BRIGHTNESS, "pbarempty", theme_image, &te.brightness_pbarempty_pixmap},
		{BRIGHTNESS, "pbarfull",  theme_image, &te.brightness_pbarfull_pixmap},
		{BRIGHTNESS, "pbarstep",  theme_int,   &te.brightness_pbarstep},
		{VOLUME,     "image",     theme_image, &te.volume_pixmap},
		{VOLUME,     "mute",      theme_image, &te.mute_pixmap},
		{VOLUME,     "pbarempty", theme_image, &te.volume_pbarempty_pixmap},
		{VOLUME,     "pbarfull",  theme_image, &te.volume_pbarfull_pixmap},
		{VOLUME,     "pbarstep",  theme_int,   &te.volume_pbarstep},
		{MOUSE,      "image",     theme_image, &te.mouse_pixmap},
		{MOUSE,      "tpmode0",   theme_image, &te.mouse_tp0_pixmap},
		{MOUSE,      "tpmode1",   theme_image, &te.mouse_tp1_pixmap},
		{MOUSE,      "tpmode2",   theme_image, &te.mouse_tp2_pixmap},
		{MOUSE,      "tpmode3",   theme_image, &te.mouse_tp3_pixmap},
		{BATTERY,    "image",     theme_image, &te.battery_pixmap},
		{SLEEP,      "image",     theme_image, &te.sleep_pixmap},
		{SLEEP,      "pbarempty", theme_image, &te.sleep_pbarempty_pixmap},
		{SLEEP,      "pbarfull",  theme_image, &te.sleep_pbarfull_pixmap},
		{SLEEP,      "pbarstep",  theme_int,   &te.sleep_pbarstep}
	};

	te.brightness_pixmap			= NULL;
	te.brightness_pbarempty_pixmap	= NULL;
	te.brightness_pbarfull_pixmap	= NULL;
	te.brightness_pbarstep			= 1;
	te.volume_pixmap				= NULL;
	te.mute_pixmap					= NULL;
	te.volume_pbarempty_pixmap		= NULL;
	te.volume_pbarfull_pixmap		= NULL;
	te.volume_pbarstep				= 1;
	te.mouse_pixmap					= NULL;
	te.mouse_tp0_pixmap				= NULL;
	te.mouse_tp1_pixmap				= NULL;
	te.mouse_tp2_pixmap				= NULL;
	te.mouse_tp3_pixmap				= NULL;
	te.battery_pixmap				= NULL;
	te.sleep_pixmap					= NULL;
	te.sleep_pbarempty_pixmap		= NULL;
	te.sleep_pbarfull_pixmap		= NULL;
	te.sleep_pbarstep				= 1;

	err = theme_load_data(td, themedef, sizeof(themedef) / sizeof(struct themeoption));
	if (err != 0) {
		layout_macosx_exit (td);
		return -1;
	} else {
		td->user_data = (void*) &te;
		/* install callbacks for popups here */
		return 0;
	}
}

void
layout_macosx_exit (struct theme *td)
{
	struct layout_macosx *te = (struct layout_macosx*) td->user_data;
	if (te != NULL) {
		if (te->brightness_pixmap != NULL)
			g_object_unref(te->brightness_pixmap);
		if (te->brightness_pbarempty_pixmap != NULL)
			g_object_unref(te->brightness_pbarempty_pixmap);
		if (te->brightness_pbarfull_pixmap != NULL)
			g_object_unref(te->brightness_pbarfull_pixmap);
		if (te->volume_pixmap != NULL)
			g_object_unref(te->volume_pixmap);
		if (te->mute_pixmap != NULL)
			g_object_unref(te->mute_pixmap);
		if (te->volume_pbarempty_pixmap != NULL)
			g_object_unref(te->volume_pbarempty_pixmap);
		if (te->volume_pbarfull_pixmap != NULL)
			g_object_unref(te->volume_pbarfull_pixmap);
		if (te->mouse_pixmap != NULL)
			g_object_unref(te->mouse_pixmap);
		if (te->mouse_tp0_pixmap != NULL)
			g_object_unref(te->mouse_tp0_pixmap);
		if (te->mouse_tp1_pixmap != NULL)
			g_object_unref(te->mouse_tp1_pixmap);
		if (te->mouse_tp2_pixmap != NULL)
			g_object_unref(te->mouse_tp2_pixmap);
		if (te->mouse_tp3_pixmap != NULL)
			g_object_unref(te->mouse_tp3_pixmap);
		if (te->battery_pixmap != NULL)
			g_object_unref(te->battery_pixmap);
		if (te->sleep_pixmap != NULL)
			g_object_unref(te->sleep_pixmap);
		if (te->sleep_pbarempty_pixmap != NULL)
			g_object_unref(te->sleep_pbarempty_pixmap);
		if (te->sleep_pbarfull_pixmap != NULL)
			g_object_unref(te->sleep_pbarfull_pixmap);
	}
}

int
layout_macosx_attach (struct theme *td, GtkWidget *window)
{
	return 0;
}

void
layout_macosx_update (struct theme *td, int popup, ...)
{
}
