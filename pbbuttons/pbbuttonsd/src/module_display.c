/* --------------------------------------------------------------------------
 * module_display.c
 * code for module display
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * -------------------------------------------------------------------------*/

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>

#include "input_manager.h"
#include "errorcodes.h"
#include "module_sipc.h"
#include "module_display.h"
#include "support.h"
#include "taglist.h"
#include "tags.h"

struct moddata_display {
	void *handle;
	char *fbdev;	/* pathname of the framebuffer device */
	int ctrl_fb;			/* 1, if framebuffer should be blanked too */
	int level;                         /* current backlight level */
	int dimmed;                            /* =1, when backlight is dimmed, =2, when it is switched off */
	unsigned short keybrightup;	/* keycodes and modifiers for controls */
	unsigned short modbrightup;
	unsigned short keybrightdn;
	unsigned short modbrightdn;
	int backlightmax;                      /* maximum brightness level of backlight */
} modbase_display;

int
display_init (void *handle, struct tagitem *taglist)
{
	struct moddata_display *base = &modbase_display;
	struct tagitem args[] = {{ TAG_BACKLIGHTMAX, -1 },
					      { TAG_BACKLIGHTLEVEL, -1 },
					      { TAG_END, 0 }};
	int rc;

	static char devbuffer_fb[STDBUFFERLEN];
	sprintf(devbuffer_fb, DEFAULT_FB_DEVICE);

	process_queue (QUERYQUEUE, args);
	base->handle		= handle;
	base->fbdev		= devbuffer_fb;
	base->ctrl_fb		= 0;                   /* disabled by default */
	base->level		= args[1].data;
	base->dimmed		= 0;
	base->keybrightup	= KEY_BRIGHTNESSUP;
	base->modbrightup	= MOD_NONE;
	base->keybrightdn	= KEY_BRIGHTNESSDOWN;
	base->modbrightdn	= MOD_NONE;
	base->backlightmax	= args[0].data;

	if ((rc = display_set_config (taglist)))   /* interprete configfile */
		return rc;         /* critcal error occured, abort program */

	register_function (KBDQUEUE, display_keyboard);
	register_function (QUERYQUEUE, display_query);
	register_function (CONFIGQUEUE, display_configure);
	return 0;
}

int
display_exit ()
{
	return 0;
}

void
display_keyboard (struct tagitem *taglist)
{
	struct moddata_display *base = &modbase_display;
	int code, value, mod, level;

	code = (int) tagfind (taglist, TAG_KEYCODE, 0);
	value = (int) tagfind (taglist, TAG_KEYREPEAT, 0);
	mod = (int) tagfind (taglist, TAG_MODIFIER, 0);

	if (value) {
		if ((code == base->keybrightup) && ((mod & ~MOD_SHIFT) == base->modbrightup))
			level = display_change_brightness (mod & MOD_SHIFT ? OP_BRIGHTNESS_MAX : OP_BRIGHTNESS_UP);
		else if ((code == base->keybrightdn) && ((mod & ~MOD_SHIFT) == base->modbrightdn))
			level = display_change_brightness (mod & MOD_SHIFT ? OP_BRIGHTNESS_MIN : OP_BRIGHTNESS_DOWN);
		else return;
		singletag_to_clients(CHANGEVALUE, TAG_BRIGHTNESS, level);
	}
}

void
display_query (struct tagitem *taglist)
{
	struct moddata_display *base = &modbase_display;

	while (taglist->tag != TAG_END) {
		switch (taglist->tag) {
		case TAG_BRIGHTNESSUPKEY:
			taglist->data = base->keybrightup;
			break;
		case TAG_BRIGHTNESSUPMOD:
			taglist->data = base->modbrightup;
			break;
		case TAG_BRIGHTNESSDOWNKEY:
			taglist->data = base->keybrightdn;
			break;
		case TAG_BRIGHTNESSDOWNMOD:
			taglist->data = base->modbrightdn;
			break;
		case TAG_BRIGHTNESS:
			taglist->data = process_queue_single (QUERYQUEUE, TAG_BACKLIGHTLEVEL, -1);
			break;
		case TAG_BRIGHTNESSMAX:
			taglist->data = base->backlightmax;
			break;
		case TAG_FRAMEBUFFERDEVICE:
			taglist->data = (long) base->fbdev;
			break;
		case TAG_BLANKFRAMEBUFFER:
			taglist->data = base->ctrl_fb;
		}
		taglist++;
	}
}

void
display_configure (struct tagitem *taglist)
{
	display_set_config(taglist);
}

int
display_set_config (struct tagitem *taglist)
{
	struct moddata_display *base = &modbase_display;
	int val, rc = 0, err;

	while (taglist->tag != TAG_END) {
		switch (taglist->tag) {
		case TAG_BRIGHTNESSOP:
			display_change_brightness (taglist->data);
			break;
		case TAG_BRIGHTNESS:
			val = display_set_brightness (taglist->data);
			if (val != -1)
				singletag_to_clients(CHANGEVALUE, TAG_BRIGHTNESS, val);
			break;
		case TAG_BRIGHTNESSUPKEY:
			base->keybrightup = taglist->data;
			break;
		case TAG_BRIGHTNESSUPMOD:
			base->modbrightup = taglist->data;
			break;
		case TAG_BRIGHTNESSDOWNKEY:
			base->keybrightdn = taglist->data;
			break;
		case TAG_BRIGHTNESSDOWNMOD:
			base->modbrightdn = taglist->data;
			break;
		case TAG_FRAMEBUFFERDEVICE:
			if ((err = copy_path (base->handle, (char *) taglist->data, base->fbdev, TYPE_CHARDEV)))
				rc = tagerror (taglist, err);
			break;
		case TAG_BLANKFRAMEBUFFER:
			base->ctrl_fb = taglist->data;
		}
		taglist++;
	}
	return rc;
}

int
display_set_brightness(int level)
{
	struct moddata_display *base = &modbase_display;

	if (level > BACKLIGHT_MAX)
		level = BACKLIGHT_MAX;
	if (level < BACKLIGHT_OFF)
		level = BACKLIGHT_OFF;
	base->level = level;
	return display_change_brightness(OP_BRIGHTNESS_SET);
}

int
display_change_brightness(int op)
{
	struct moddata_display *base = &modbase_display;
	int level = 0, level_old;

	if (((op == OP_DIM_RECOVER) && (base->dimmed == 0)) ||
	     ((op == OP_DIM_LIGHT) && (base->dimmed >= 1)) ||
	     ((op == OP_DIM_OFF) && (base->dimmed == 2)))
		return base->level;

	if ((level = process_queue_single (QUERYQUEUE, TAG_BACKLIGHTLEVEL, -1)) >= 0) {
		level_old = level;
		if ((level > 1) && (base->dimmed))          /* someone else increased brightness? */
			base->dimmed = 0;                       /* so we can't stay dimmed. */
		if ((base->dimmed == 0) && (op != OP_BRIGHTNESS_SET))
			if (base->level != level)             /* someone else changed brightness */
				base->level = level;         /* so we must sychonize our brightness level */
		level = base->level;

		switch (op) {
		case OP_BRIGHTNESS_UP:
			if (level < BACKLIGHT_MAX)
				level++;
			break;
		case OP_BRIGHTNESS_DOWN:
			if (level > BACKLIGHT_OFF)
				level--;
			break;
		case OP_BRIGHTNESS_MIN:
			level = BACKLIGHT_MIN;
			break;
		case OP_BRIGHTNESS_MAX:
			level = BACKLIGHT_MAX;
			break;
		case OP_DIM_LIGHT:
			if (level > BACKLIGHT_OFF)  /* if level = 0 then let it as it is because it is the user's will */
				level = BACKLIGHT_MIN;  /* otherwise set it to minimum level */
			break;
		case OP_DIM_OFF:
			level = BACKLIGHT_OFF;
			break;
		case OP_DIM_RECOVER:
			if (level == BACKLIGHT_OFF)
				level = BACKLIGHT_MIN;    /* don't recover zero display brightness */
			break;
		}

		switch (op) {
		case OP_BRIGHTNESS_UP:
		case OP_BRIGHTNESS_DOWN:
		case OP_BRIGHTNESS_MIN:
		case OP_BRIGHTNESS_MAX:
		case OP_BRIGHTNESS_SET:
		case OP_DIM_RECOVER:
			base->level = level;
			base->dimmed = 0;
			break;
		case OP_DIM_LIGHT:
			base->dimmed = 1;
			break;
		case OP_DIM_OFF:
			base->dimmed = 2;
			break;
		}
		process_queue_single (CONFIGQUEUE, TAG_BACKLIGHTLEVEL, level);
		if (((level == 0) && (level_old != 0)) || ((level != 0) && (level_old == 0)))
			display_framebuffer (level ? 1: 0);
		return level;
	}
	return -1;
}

void
display_framebuffer (int on)
{
	struct moddata_display *base = &modbase_display;
	int fd = -1;

	if (base->ctrl_fb) {
		if ((fd = open(base->fbdev, O_RDWR)) >= 0) {    /* open framebuffer device */
			ioctl(fd, FBIOBLANK, !on);
			close (fd);
		}
	}
}


