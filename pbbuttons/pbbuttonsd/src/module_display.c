/**
 * Business code to control Display Brightness and Keyboard Illumination
 * 
 * This module contains the machine independent logic to control the
 * display brightness and the keyboard illumination. If an ambient light
 * sensor is available in the system, it is taken into account too.
 *
 * This module does not access the display or sensors directly because
 * this might be different od different computers. It needs a module
 * containing the machine layer to work, that controls the actual devices
 * according the orders from this module.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published
 * by the Free Software Foundation (http://www.gnu.org/licenses/gpl.html)
 *
 * @file    src/module_display.c
 * @author  Matthias Grimm <matthias.grimm@users.sourceforge.net>
 */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <strings.h>
#include <time.h>
#include <math.h>
#include "pbbinput.h"
#include <pbb.h>

#include "input_manager.h"
#include "module_display.h"
#include "support.h"
#include "gettext_macros.h"

#include "class_config.h"

#include <linux/radeonfb.h>

#include "debug.h"

#define VAL2PERCENT(x,max)  (x * 100 / max)
#define PERCENT2VAL(x,max)  (x * max / 100)

#define SECTION "MODULE DISPLAY"

struct moddata_display {
	char *fbdev;         /* pathname of the framebuffer device */
	struct display_flags flags;
	struct display_light lcdlight; /* structures for LCD light control */
	struct display_light kbdlight; /* structures for keyboard light control */

	int autoadj_min_bat;   /* autoadjustment range parameters */
	int autoadj_max_bat;
	int autoadj_min_ac;
	int autoadj_max_ac;

	int kbdon_brightness;   /* keyboard brightness after switch on */
	
	unsigned short keylcdup;  /* keycodes and modifiers */
	unsigned short modlcdup;   /*     for LCD backlight controls */
	unsigned short keylcddn;
	unsigned short modlcddn;
	unsigned short keykbdup;    /* keycodes and modifiers */
	unsigned short modkbdup;    /*     for keyboard illumination controls */
	unsigned short keykbddn;
	unsigned short modkbddn;
	unsigned short keykbdon;
	unsigned short modkbdon;
	unsigned short keymirror;  /* keycode for CRT mirror key */
	unsigned short modmirror;
} modbase_display;

int
display_init ()
{
	struct moddata_display *base = &modbase_display;
	struct tagitem args[] = {{ TAG_BACKLIGHTMAX, 0 },
	                         { TAG_BACKLIGHTLEVEL, -1 },
	                         { TAG_KEYBLIGHTMAX, 0 },
	                         { TAG_AMBIENTLIGHT, -1 },
	                         { TAG_END, 0 }};
	int level;

	base->fbdev = config_get_string (SECTION, "Device_FB", DEFAULT_FB_DEVICE);

	/* get some information from hardware module */
	process_queue (QUERYQUEUE, args);

	/* if no backlight controller was registered TAG_BACKLIGHTLEVEL
	 * would return -1 which must be converted to be in brightness
	 * range. furtheron a flag saves this information.
	 */
	base->flags.nobacklight = 0;
	if ((level = (int) tagfind (args, TAG_BACKLIGHTLEVEL, -1)) == -1) {
		level = (int) tagfind (args, TAG_BACKLIGHTMAX, 0);
		base->flags.nobacklight = 1;
	}

	base->lcdlight.current     = level;
	base->lcdlight.target      = level;
	base->lcdlight.max         = (int) tagfind (args, TAG_BACKLIGHTMAX, 0);
	base->lcdlight.backup      = level;
	base->lcdlight.offset      = 0;
	base->lcdlight.threshold   = config_get_percent (SECTION, "LCD_Threshold", 94);
	base->lcdlight.isrunning   = 0;
	display_set_fading (&base->lcdlight, config_get_int (SECTION, "LCD_FadingSpeed", 0));

	base->kbdlight.current     = 0;
	base->kbdlight.target      = 0;
	base->kbdlight.max         = (int) tagfind (args, TAG_KEYBLIGHTMAX, 0);
	base->kbdlight.backup      = 0;
	base->kbdlight.offset      = 0;
	base->kbdlight.threshold   = config_get_percent (SECTION, "KBD_Threshold", 28);
	base->kbdlight.isrunning   = 0;
	display_set_fading (&base->kbdlight, config_get_int (SECTION, "KBD_FadingSpeed", 0));
	process_queue_single (CONFIGQUEUE, TAG_KEYBLIGHTLEVEL, base->kbdlight.current);

	/* change the current brightness levels for LCD backlight and keyboard
	 * illumination if there are some set in the configuration file.
	 */
	if ((level = config_get_percent (SECTION, "LCD_Brightness", -1)) != -1)
		display_set_lcdbrightness (PERCENT2VAL(level, base->lcdlight.max));
	if ((level = config_get_percent (SECTION, "KBD_Brightness", -1)) != -1)
		display_set_kbdbrightness (PERCENT2VAL(level, base->kbdlight.max));

	base->keylcdup	= config_get_keycode (SECTION, "LCD_IllumUpKey", KEY_BRIGHTNESSUP);
	base->modlcdup	= config_get_modmask (SECTION, "LCD_IllumUpKey", MOD_NONE);
	base->keylcddn	= config_get_keycode (SECTION, "LCD_IllumDownKey", KEY_BRIGHTNESSDOWN);
	base->modlcddn	= config_get_modmask (SECTION, "LCD_IllumDownKey", MOD_NONE);
	base->keykbdup	= config_get_keycode (SECTION, "KBD_IllumUpKey", KEY_KBDILLUMUP);
	base->modkbdup	= config_get_modmask (SECTION, "KBD_IllumUpKey", MOD_NONE);
	base->keykbddn	= config_get_keycode (SECTION, "KBD_IllumDownKey", KEY_KBDILLUMDOWN);
	base->modkbddn	= config_get_modmask (SECTION, "KBD_IllumDownKey", MOD_NONE);
	base->keykbdon	= config_get_keycode (SECTION, "KBD_IllumOnKey", KEY_KBDILLUMTOGGLE);
	base->modkbdon	= config_get_modmask (SECTION, "KBD_IllumOnKey", MOD_NONE);
	base->keymirror = config_get_keycode (SECTION, "CRT_MirrorKey", KEY_F7);
	base->modmirror = config_get_modmask (SECTION, "CRT_MirrorKey", MOD_CTRL);

	/* Set limits for the automatic brightness controller.
	 * The automatic brightness controller is only able to change
	 * the LCD brightness within the following limits. Outside
	 * this boundaries the brightness level will be kept constant
	 * and only the user is able to request a brightness level
	 * behind this limits with the brightness keys.
	 */
	base->autoadj_min_bat = config_get_percent (SECTION, "LCD_AutoAdjMin_Bat",  1);
	base->autoadj_max_bat = config_get_percent (SECTION, "LCD_AutoAdjMax_Bat", 54);
	base->autoadj_min_ac  = config_get_percent (SECTION, "LCD_AutoAdjMin_AC",   1);
	base->autoadj_max_ac  = config_get_percent (SECTION, "LCD_AutoAdjMax_AC", 100);
	
	/* Saved brightness for kbd on/off key
	 * The KBD_OnBrightness value is configured as percentage and must
	 * be transformed to a real backlight level the display module work
	 * with. This is done here and also in the function handle_tags()
	 */
	level = config_get_percent (SECTION, "KBD_OnBrightness", 0);
	base->kbdon_brightness = PERCENT2VAL(level, base->kbdlight.max);
	if (base->kbdon_brightness < KBD_BRIGHTNESS_MIN)
		base->kbdon_brightness = KBD_BRIGHTNESS_MIN;
	
	base->flags.status 	   = STATUS_NORMAL;
	base->flags.lmu_enable = tagfind(args, TAG_AMBIENTLIGHT, -1) == (tag_t) -1 ? 0 : 1;

	/* framebuffer disabled by default  */
	base->flags.ctrl_fb = config_get_boolean (SECTION, "UseFBBlank", FALSE); 

	/* don't dim to complete darkness by default */
	base->flags.dimfullydark = config_get_boolean (SECTION, "DimFullyDark", FALSE); 

	/* lcd and keyboard should react on ambient light if available */
	base->flags.lcd_autoadjust = config_get_boolean (SECTION, "LCD_AutoAdjust", TRUE); 
	base->flags.kbd_autoadjust = config_get_boolean (SECTION, "KBD_AutoAdjust", TRUE); 

	/* cover open by default same as in laptop module */
	base->flags.coveropen = 1;

	/* This value must be set to 1 if the initial value of kbd_onbrightness should
	 * take effect but this will block KBD autoadjustment mode. In KBD autoadjustement
	 * mode the initial value makes no sense so we set the flag dependent of the
	 * users autoadjustment settings.
	 * In case somebody set the keyboard brightness from extern the kbd_switchedoff
	 * flag will always be 0 except the current brightness is zero (dark). This flag
	 * status is set by display_handle_tags(), TAG_KBDBRIGHTNESS.
	 */
	if (base->kbdlight.current == 0)
		base->flags.kbd_switchedoff= !base->flags.kbd_autoadjust; 

	register_function (KBDQUEUE, display_keyboard);
	register_function (QUERYQUEUE, display_query);
	register_function (CONFIGQUEUE, display_configure);
	register_function (T1000QUEUE, display_ambienttimer);
	return 0;
}

void
display_exit ()
{
	struct moddata_display *base = &modbase_display;

	g_free (base->fbdev);
}

/* This functions handles keyboard events
 * The keyboard illumination can be switched on/off with a
 * special key. Because the current brightness value could
 * not be read from hardware, it is saved statically in
 * this function. This is not the best sollution, but this
 * won't conflicting with the backup value needed by the
 * automatic adjustment function.
 * In autoadjust mode the appropriate keys change their
 * meaning. Instead of modifying the brightness directly the
 * keys now modify an offset that will shift the characteristic
 * curve for automatic brightness adjustment up or down a bit.
 * Although automatic adjustment ist enable the user keep
 * control over the brightness.
 * Functions using the shift modifier is disabled during
 * automatic control.
 */
void
display_keyboard (struct tagitem *taglist)
{
	struct moddata_display *base = &modbase_display;
	int code, value, mod, lcdstep, kbdstep, tmp;
	int level = 0, changed = 0;

	code = (int) tagfind (taglist, TAG_KEYCODE, 0);
	value = (int) tagfind (taglist, TAG_KEYREPEAT, 0);
	mod = (int) tagfind (taglist, TAG_MODIFIER, 0);

	if (value && base->flags.coveropen) {
		lcdstep = (base->lcdlight.max >> 4) + 1;
		kbdstep = (base->kbdlight.max >> 4) + 1;

		/* key for video mirroring */
		if ((code == base->keymirror) && (mod == base->modmirror))
			if ((tmp = display_switchmirror ()) != -1)
				singletag_to_clients(CHANGEVALUE, TAG_CRTMIRROR, tmp);
		
		/* keys for LCD brightness control */
		if ((code == base->keylcdup) && ((mod & ~MOD_SHIFT) == base->modlcdup)) {
			/* somebody might have changed the brightness level directly so
			 * check if we are still synchron here
			 */
			display_sync_lcdbrightness ();
			
			/* .target and .current will normally be the same value synchronized
			 * by the display_timer() function. We use .target here because the
			 * powersave module might have given an order to change brightness.
			 * In case fading was activated this order would not be fullfilled
			 * yet (only .target has been set accordingly) and if we used
			 * .current here we would overwrite it.
			 */
			level = mod & MOD_SHIFT ? base->lcdlight.max : base->lcdlight.target + lcdstep;
			changed = 1;
		} else if ((code == base->keylcddn) && ((mod & ~MOD_SHIFT) == base->modlcddn)) {
			display_sync_lcdbrightness ();  /* same as brightness up */
			level = mod & MOD_SHIFT ? LCD_BRIGHTNESS_MIN : base->lcdlight.target - lcdstep;
			changed = 1;
		}
		
		/* keys for KBD illumination control */
		if ((code == base->keykbdup) && ((mod & ~MOD_SHIFT) == base->modkbdup)) {
			if (base->flags.kbd_switchedoff) {
				base->kbdlight.current = base->kbdon_brightness;
				base->flags.kbd_switchedoff = 0;
			}
			level = mod & MOD_SHIFT ? base->kbdlight.max : base->kbdlight.current + kbdstep;
			changed = 2;
		} else if ((code == base->keykbddn) && ((mod & ~MOD_SHIFT) == base->modkbddn)) {
			if (base->flags.kbd_switchedoff) {
				base->kbdlight.current = base->kbdon_brightness;
				base->flags.kbd_switchedoff = 0;
			}
			level = mod & MOD_SHIFT ? KBD_BRIGHTNESS_MIN : base->kbdlight.current - kbdstep;
			changed = 2;
		} else if (base->flags.lmu_enable && (code == base->keykbdon) && (mod == base->modkbdon)) {
			if (base->flags.kbd_switchedoff) {
				level = base->kbdon_brightness;
				base->flags.kbd_switchedoff = 0;
			} else {
				base->kbdon_brightness = base->kbdlight.current;
				base->flags.kbd_switchedoff = 1;
				level = KBD_BRIGHTNESS_OFF;
			}
			level = display_set_kbdbrightness(level);
			singletag_to_clients(CHANGEVALUE, TAG_KBDBRIGHTNESS,
					             VAL2PERCENT(level, base->kbdlight.max));
		}

		switch (changed) {
		case 1:  /* LCD brightness level changed by keys */
			if (base->flags.lmu_enable && base->flags.lcd_autoadjust) {
				if (mod & MOD_SHIFT)
					break;   /* shift modifier disabled in automatic mode */
				base->lcdlight.offset += (level - base->lcdlight.current) > 0 ? lcdstep : -lcdstep;
				tmp = base->lcdlight.current - base->lcdlight.offset;
				if (tmp + base->lcdlight.offset > base->lcdlight.max)
					base->lcdlight.offset = base->lcdlight.max - tmp;
				if (tmp + base->lcdlight.offset < 1)
					base->lcdlight.offset = -tmp;
/*	CHECK:			base->lcdlight.offset = -tmp + 1; */
				level = tmp + base->lcdlight.offset;
			}
#if defined (DEBUG) && AMBIENT
			printf ("               Offset: %3d, level: %3d\n", base->lcdlight.offset, level);
#endif
			level = display_set_lcdbrightness(level);
			singletag_to_clients(CHANGEVALUE, TAG_LCDBRIGHTNESS,
					             VAL2PERCENT(level, base->lcdlight.max));
			break;
		case 2:  /* Keyboard illumination level changed by keys */
			if (base->flags.lmu_enable) {
				if (base->flags.kbd_autoadjust) {
					if (mod & MOD_SHIFT)
						break;   /* shift modifier disabled in automatic mode */
					tmp = base->kbdlight.current - base->kbdlight.offset;
					base->kbdlight.offset += (level - base->kbdlight.current) > 0 ? kbdstep : -kbdstep;
					if (tmp + base->kbdlight.offset > base->kbdlight.max)
						base->kbdlight.offset = base->kbdlight.max - tmp;
					if (tmp + base->kbdlight.offset < 0)
						base->kbdlight.offset = -tmp;
					level = tmp + base->kbdlight.offset;
				}
				level = display_set_kbdbrightness(level);
				singletag_to_clients(CHANGEVALUE, TAG_KBDBRIGHTNESS,
						             VAL2PERCENT(level, base->kbdlight.max));
			}
			break;
		}
	}
}

/* The following two timer functions will set the brightness
 * level for the LCD and keyboard backlight. The timer will
 * be dynamically configured to be able to switch the brightness
 * hard or smooth from one level to another. 
 * After the timer function did their job it will disable itself.
 * A new brightness change request will launch another timer.
 */
gboolean
display_lcdtimer (gpointer data)	
{
	struct moddata_display *base = &modbase_display;
	struct display_light *illu = &base->lcdlight;

	if (illu->current != illu->target) {
		if (illu->fading && abs(illu->current - illu->target) >= illu->fadingstep) {
			if (illu->current > illu->target)  /* target is darker as current */
				illu->current -= illu->fadingstep; 
			else                               /* target is brighter as current */
				illu->current += illu->fadingstep;
		} else
			illu->current = illu->target;

		process_queue_single (CONFIGQUEUE, TAG_BACKLIGHTLEVEL, illu->current);
		display_framebuffer (illu->current ? 1: 0);
		return TRUE;
	}

#if defined(DEBUG) && DISPLAYTIMER
	struct timeval endtime;
	double time;

	gettimeofday (&endtime, NULL);
	time = (endtime.tv_sec  - illu->start.tv_sec)  * 1000 +
		   (endtime.tv_usec - illu->start.tv_usec) / 1000;

	print_msg (PBB_INFO, "DBG: LCD Display total time: %fms, time per step: %fms\n",
			        time, time / illu->steps); 
	print_msg (PBB_INFO, "DBG: LCD Display Timer stopped.\n");
#endif
	illu->isrunning = 0;
	return FALSE;
}

gboolean
display_kbdtimer (gpointer data)	
{
	struct moddata_display *base = &modbase_display;
	struct display_light *illu = &base->kbdlight;

	if (base->flags.lmu_enable) {
		if (illu->current != illu->target) {
			if (illu->fading && abs(illu->current - illu->target) >= illu->fadingstep) {
				if (illu->current > illu->target)  /* target is darker as current */
					illu->current -= illu->fadingstep; 
				else                               /* target is brighter as current */
					illu->current += illu->fadingstep;
			} else
				illu->current = illu->target;

			process_queue_single (CONFIGQUEUE, TAG_KEYBLIGHTLEVEL, illu->current);
			return TRUE;
		}

#if defined(DEBUG) && DISPLAYTIMER
		struct timeval endtime;
		double time;

		gettimeofday (&endtime, NULL);
		time = (endtime.tv_sec  - illu->start.tv_sec)  * 1000 +
			   (endtime.tv_usec - illu->start.tv_usec) / 1000;

		print_msg (PBB_INFO, "DBG: KBD Display total time: %fms, time per step: %fms\n",
				        time, time / illu->steps); 
		print_msg (PBB_INFO, "DBG: KBD Display Timer stopped.\n");
#endif
	}
	illu->isrunning = 0;
	return FALSE;
}


/* Timer function called every second
 * In this function the automatic brighness adjustments for
 * LCD and keyboard are done.
 * The equations to calculate the new values allow values
 * generated out of range. This doesn't matter as long as
 * the function display_set_lcdbrightness() clip them to the
 * valid range.
 */
void
display_ambienttimer (struct tagitem *taglist)
{
	struct moddata_display *base = &modbase_display;
	long ambient;
	int level, lcdmax, lcdmin, ac, percent;

	if (base->flags.lmu_enable && base->flags.status == STATUS_NORMAL) {
		/* process this code only if a LMU is present and the display
		 * is not dimmed or switched off
		 */
		ac = process_queue_single (QUERYQUEUE, TAG_POWERSOURCE, 1);
		percent = ac ? base->autoadj_min_ac : base->autoadj_min_bat; 
		lcdmin  = base->lcdlight.max * percent / 100;
		if (lcdmin == 0) lcdmin = 1;

		percent = ac ? base->autoadj_max_ac : base->autoadj_max_bat;
		lcdmax  = base->lcdlight.max * percent / 100;
		if (lcdmax == 0) lcdmax = 1;

		if ((ambient = process_queue_single (QUERYQUEUE, TAG_AMBIENTLIGHT, -1)) > -1) {
			if (base->flags.kbd_autoadjust && !base->flags.kbd_switchedoff) {
				level = -base->kbdlight.max * ambient/base->kbdlight.threshold
				    + base->kbdlight.max;
				if (level + base->kbdlight.offset > base->kbdlight.max)
					base->kbdlight.offset = base->kbdlight.max - level;
				if (level + base->kbdlight.offset < 1)
					base->kbdlight.offset = -level;
				level += base->kbdlight.offset; 
				display_set_kbdbrightness(level);
			}
			
			/* CHECK: */
			/* skip the autoadjustment if the current brightness level is zero.
			 * It's users will and we don't want to interfere with it */
			if (base->flags.lcd_autoadjust && base->lcdlight.current != 0) {
				level = (base->lcdlight.max * ambient/base->lcdlight.threshold) + 1;
				if (level > lcdmax) level = lcdmax;
				if (level < lcdmin) level = lcdmin;
				if (level + base->lcdlight.offset > base->lcdlight.max)
					base->lcdlight.offset = base->lcdlight.max - level;
				if (level + base->lcdlight.offset < 1)
					base->lcdlight.offset = -level + 1;
				level += base->lcdlight.offset; /* offset due to manual adjustment */
#if defined (DEBUG) && AMBIENT
				if (base->lcdlight.target != level)
					printf("Ambient: %3ld%%, Offset: %3d, level: %3d / %d\n",
						ambient, base->lcdlight.offset, level, base->lcdlight.max);
#endif
				display_set_lcdbrightness(level);
			}
		}
	}
}

void
display_query (struct tagitem *taglist)
{
	display_handle_tags (MODE_QUERY, taglist);
}

void
display_configure (struct tagitem *taglist)
{
	display_handle_tags (MODE_CONFIG, taglist);
}

void
display_handle_tags (int cfgure, struct tagitem *taglist)
{
	struct moddata_display *base = &modbase_display;
	int err, level;

	while (taglist->tag != TAG_END) {
		switch (taglist->tag) {
		case TAG_BRIGHTNESSOP:  /* private tag */
			if (cfgure)	display_change_brightness (taglist->data);
			break;
		case TAG_LCDBRIGHTNESS:
			if (cfgure) {
				level = taglist->data > 100 ? 100 : taglist->data;  /* level in percent */
				level = display_set_lcdbrightness (PERCENT2VAL(level, base->lcdlight.max));
				singletag_to_clients(CHANGEVALUE, TAG_LCDBRIGHTNESS,
						             VAL2PERCENT(level, base->lcdlight.max));
			} else
				taglist->data = base->flags.nobacklight ? -1 :
					VAL2PERCENT(base->lcdlight.current, base->lcdlight.max);
			break;
//		case TAG_LCDBRIGHTNESSMAX:  /* deprecated */
//			if (cfgure)	tagerror (taglist, E_NOWRITE);
//			else		taglist->data = base->lcdlight.max;
//			break;
		case TAG_LCDFADINGSPEED:
			if (cfgure) {
				display_set_fading (&base->lcdlight, taglist->data);
				config_set_int (SECTION, "LCD_FadingSpeed", taglist->data);
			} else
				taglist->data = display_get_fading (&base->lcdlight);
			break;
		case TAG_KBDBRIGHTNESS:
			if (cfgure) {
				level = taglist->data > 100 ? 100 : taglist->data;  /* level in percent */
				if (level > 100) level = 100;
				if (level < 0)   level = 0;
				level = display_set_kbdbrightness (PERCENT2VAL(level, base->kbdlight.max));
				if (level > 0)   base->flags.kbd_switchedoff = 0;
				singletag_to_clients(CHANGEVALUE, TAG_KBDBRIGHTNESS,
						             VAL2PERCENT(level, base->kbdlight.max));
			} else
				taglist->data = VAL2PERCENT(base->kbdlight.current, base->kbdlight.max);
			break;
		case TAG_KBDONBRIGHTNESS:
			if (cfgure) {
				level = taglist->data > 100 ? 100 : taglist->data;  /* level in percent */
				config_set_percent (SECTION, "KBD_OnBrightness", level);
				base->kbdon_brightness = PERCENT2VAL(level, base->kbdlight.max);
				if (base->kbdon_brightness < KBD_BRIGHTNESS_MIN)
					base->kbdon_brightness = KBD_BRIGHTNESS_MIN;
			} else
				taglist->data = VAL2PERCENT(base->kbdon_brightness, base->kbdlight.max);
			break;
//		case TAG_KBDBRIGHTNESSMAX:  /* deprecated */
//			if (cfgure)	tagerror (taglist, E_NOWRITE);
//			else		taglist->data = base->kbdlight.max;
//			break;
		case TAG_KBDFADINGSPEED:
			if (cfgure)	{
				display_set_fading (&base->kbdlight, taglist->data);
				config_set_int (SECTION, "KBD_FadingSpeed", taglist->data);
			} else
				taglist->data = display_get_fading (&base->kbdlight);
			break;
		case TAG_LCDILLUMUPKEY:
			if (cfgure)	{
				base->keylcdup = taglist->data;
				config_set_keymod (SECTION, "LCD_IllumUpKey", taglist->data, base->modlcdup);
			} else
				taglist->data = base->keylcdup;
			break;
		case TAG_LCDILLUMUPMOD:
			if (cfgure)	{
				base->modlcdup = taglist->data;
				config_set_keymod (SECTION, "LCD_IllumUpKey", base->keylcdup, taglist->data);
			} else
				taglist->data = base->modlcdup;
			break;
		case TAG_LCDILLUMDOWNKEY:
			if (cfgure)	{
				base->keylcddn = taglist->data;
				config_set_keymod (SECTION, "LCD_IllumDownKey", taglist->data, base->modlcddn);
			} else
				taglist->data = base->keylcddn;
			break;
		case TAG_LCDILLUMDOWNMOD:
			if (cfgure)	{
				base->modlcddn = taglist->data;
				config_set_keymod (SECTION, "LCD_IllumDownKey", base->keylcddn, taglist->data);
			} else
				taglist->data = base->modlcddn;
			break;
		case TAG_KBDILLUMUPKEY:
			if (cfgure)	{
				base->keykbdup = taglist->data;
				config_set_keymod (SECTION, "KBD_IllumUpKey", taglist->data, base->modkbdup);
			} else
				taglist->data = base->keykbdup;
			break;
		case TAG_KBDILLUMUPMOD:
			if (cfgure)	{
				base->modkbdup = taglist->data;
				config_set_keymod (SECTION, "KBD_IllumUpKey", base->keykbdup, taglist->data);
			} else
				taglist->data = base->modkbdup;
			break;
		case TAG_KBDILLUMDOWNKEY:
			if (cfgure)	{
				base->keykbddn = taglist->data;
				config_set_keymod (SECTION, "KBD_IllumDownKey", taglist->data, base->modkbddn);
			} else
				taglist->data = base->keykbddn;
			break;
		case TAG_KBDILLUMDOWNMOD:
			if (cfgure)	{
				base->modkbddn = taglist->data;
				config_set_keymod (SECTION, "KBD_IllumDownKey", base->keykbddn, taglist->data);
			} else
				taglist->data = base->modkbddn;
			break;
		case TAG_KBDILLUMONKEY:
			if (cfgure)	{
				base->keykbdon = taglist->data;
				config_set_keymod (SECTION, "KBD_IllumOnKey", taglist->data, base->modkbdon);
			} else
				taglist->data = base->keykbdon;
			break;
		case TAG_KBDILLUMONMOD:
			if (cfgure)	{
				base->modkbdon = taglist->data;
				config_set_keymod (SECTION, "KBD_IllumOnKey", base->keykbdon, taglist->data);
			} else
				taglist->data = base->modkbdon;
			break;
		case TAG_CRTMIRRORKEY:
			if (cfgure)	{
				base->keymirror = taglist->data;
				config_set_keymod (SECTION, "CRT_MirrorKey", taglist->data, base->modmirror);
			} else
				taglist->data = base->keymirror;
			break;
		case TAG_CRTMIRRORMOD:
			if (cfgure)	{
				base->modmirror = taglist->data;
				config_set_keymod (SECTION, "CRT_MirrorKey", base->keymirror, taglist->data);
			} else
				taglist->data = base->modmirror;
			break;
		case TAG_FRAMEBUFFERDEVICE:
			if (cfgure) {
				if ((err = check_path ((char *) taglist->data, TYPE_CHARDEV, CPFLG_NONE)))
					tagerror (taglist, err);
				else {
					replace_string (&base->fbdev, (char *) taglist->data);
					config_set_string (SECTION, "Device_FB", base->fbdev);
				}
			} else
				taglist->data = (long) base->fbdev;
			break;
		case TAG_BLANKFRAMEBUFFER:
			if (cfgure)	{
				base->flags.ctrl_fb = taglist->data & 1;
				config_set_boolean (SECTION, "UseFBBlank", base->flags.ctrl_fb); 
			} else
				taglist->data = base->flags.ctrl_fb;
			break;
		case TAG_DIMFULLYDARK:
			if (cfgure)	{
				base->flags.dimfullydark = taglist->data & 1;
				config_set_boolean (SECTION, "DimFullyDark", base->flags.dimfullydark); 
			} else
				taglist->data = base->flags.dimfullydark;
			break;
		case TAG_LCDAUTOADJUST:
			if (cfgure) {
				base->lcdlight.offset = 0;
				base->flags.lcd_autoadjust = taglist->data & 1;
				config_set_boolean (SECTION, "LCD_AutoAdjust", base->flags.lcd_autoadjust); 
			} else
				taglist->data = base->flags.lcd_autoadjust;
			break;
		case TAG_KBDAUTOADJUST:
			if (cfgure) {
				base->kbdlight.offset = 0;
				base->flags.kbd_autoadjust = taglist->data & 1;
				config_set_boolean (SECTION, "KBD_AutoAdjust", base->flags.kbd_autoadjust); 
			} else
				taglist->data = base->flags.kbd_autoadjust;
			break;
		case TAG_KBDTHRESHOLD:
			if (cfgure) {
				if (taglist->data > 99)
					base->kbdlight.threshold = 99;
				else if (taglist->data < 1)
					base->kbdlight.threshold = 1;
				else
					base->kbdlight.threshold = taglist->data;
				config_set_percent (SECTION, "KBD_Threshold", base->kbdlight.threshold);
			} else
				taglist->data = base->kbdlight.threshold;
			break;
		case TAG_LCDTHRESHOLD:
			if (cfgure) {
				if (taglist->data > 99)
					base->lcdlight.threshold = 99;
				else if (taglist->data < 1)
					base->lcdlight.threshold = 1;
				else
					base->lcdlight.threshold = taglist->data;
				config_set_percent (SECTION, "LCD_Threshold", base->lcdlight.threshold);
			} else
				taglist->data = base->lcdlight.threshold;
			break;
		case TAG_LCDAUTOADJMINBAT:
			if (cfgure)	{ /* argument in percent */
				base->autoadj_min_bat = taglist->data > 100 ? 100 : taglist->data;
				config_set_percent (SECTION, "LCD_AutoAdjMin_Bat", base->autoadj_min_bat);
			} else
				taglist->data = base->autoadj_min_bat;
			break;
		case TAG_LCDAUTOADJMAXBAT:
			if (cfgure)	{ /* argument in percent */
				base->autoadj_max_bat = taglist->data > 100 ? 100 : taglist->data;
				config_set_percent (SECTION, "LCD_AutoAdjMax_Bat", base->autoadj_max_bat);
			} else
				taglist->data = base->autoadj_max_bat;
			break;
		case TAG_LCDAUTOADJMINAC:
			if (cfgure)	{ /* argument in percent */
				base->autoadj_min_ac = taglist->data > 100 ? 100 : taglist->data;
				config_set_percent (SECTION, "LCD_AutoAdjMin_AC", base->autoadj_min_ac);
			} else
				taglist->data = base->autoadj_min_ac;
			break;
		case TAG_LCDAUTOADJMAXAC:
			if (cfgure)	{ /* argument in percent */
				base->autoadj_max_ac = taglist->data > 100 ? 100 : taglist->data;
				config_set_percent (SECTION, "LCD_AutoAdjMax_AC", base->autoadj_max_ac);
			} else
				taglist->data = base->autoadj_max_ac;
			break;
		case TAG_COVERSTATUS:      /* private tag */
			if (cfgure)	base->flags.coveropen = taglist->data & 1;
			break;
		case TAG_PREPAREFORSLEEP:  /* private tag */
			if ((cfgure) && base->flags.nobacklight) {
				display_framebuffer (0);
			}
			break;
		case TAG_WAKEUPFROMSLEEP:  /* private tag */
			display_sync_lcdbrightness ();
			if ((cfgure) && base->lcdlight.current) {
				display_framebuffer (1);
			}
			/* base->coveropen must be synchronized after sleep. This is done
			 * by the module_pmac. This module sends the WAKEUPFROMSLEEP tag
			 * and after a short delay the COVERSTATUS tag so that no special
			 * actions need to be taken here.
			 */
			break;
		}
		taglist++;
	}
}

/* This functions checks the limits of a given brightness level,
 * clip it if neseccary and set it as new target.
 */
int
display_set_lcdbrightness(int level)
{
	struct moddata_display *base = &modbase_display;
	struct display_light *illu = &base->lcdlight;
	int val;
	
	if (base->flags.nobacklight) {
		if (level > 0) level = illu->max;
		illu->target = level;
		return -1;
	} else {
		val = display_clip_brightness (illu, level);
		if (illu->isrunning == 0) {
			illu->isrunning = 1;

#if defined(DEBUG) && DISPLAYTIMER
			illu->steps = abs(illu->target - illu->current);
			gettimeofday (&illu->start, NULL);
			print_msg (PBB_INFO, "DBG: LCD Display Timer started.\n");
#endif
			/* The timer needs always some more time to react as given
			 * so we decrease the time by 1 milisecond here to compensate
			 * this behaviour.
			 */
			g_timeout_add (illu->fading ? illu->fading - 1 : 9, display_lcdtimer, NULL);
		}
#if defined(DEBUG) && BRIGHTNESS
		print_msg (PBB_INFO, "DBG: LCD Brightness: %d\n", val);
#endif
		return val;
	}
}

int
display_set_kbdbrightness(int level)
{
	struct moddata_display *base = &modbase_display;
	struct display_light *illu = &base->kbdlight;
	int val;
	
	val = display_clip_brightness (illu, level);
	if (illu->isrunning == 0) {
		illu->isrunning = 1;

#if defined(DEBUG) && DISPLAYTIMER
		illu->steps = abs(illu->target - illu->current);
		gettimeofday (&illu->start, NULL);
		print_msg (PBB_INFO, "DBG: KBD Display Timer started.\n");
#endif
		/* The timer needs always some more time to react as given
		 * so we decrease the time by 1 milisecond here to compensate
		 * this behaviour.
		 */
		g_timeout_add (illu->fading ? illu->fading - 1 : 9, display_kbdtimer, NULL);
	}	
#if defined(DEBUG) && BRIGHTNESS
	print_msg (PBB_INFO, "DBG: KBD Brightness: %d\n", val);
#endif
	return val;
}

int
display_clip_brightness(struct display_light *illu, int level)
{
	if (level > illu->max)
		level = illu->max;
	if (level < 0)
		level = 0;
	illu->target = level;
	return level;
}

void
display_set_fading (struct display_light *illu, int fading)
{
	double timer, step;

	if (fading > 0) {
		timer = (double) fading / (illu->max + 1);
		step  = ceil (5.0 / timer);
		if (step < illu->max) {
			illu->fading = floor (timer * step + 0.5);
			illu->fadingstep = step;
			goto out;
		}
	}
	illu->fading = 0;
	illu->fadingstep = 1;
out:
#if defined(DEBUG) && DISPLAYTIMER
	print_msg (PBB_INFO, "DBG: Timer: %d, step: %d\n", illu->fading, illu->fadingstep);
#endif
	return;
}

int
display_get_fading (struct display_light *illu)
{
	return illu->fading * (illu->max + 1) / illu->fadingstep;
}

/* central control function for LCD backlight and keyboard
 * illumination interface to the outer world. Up to now only
 * module_powersave.c called this function.
 * status of the machine:
 *   0: normal operation, LCD on, KBD on
 *   1: dimmed, LCD min or off, KBD off
 *   2: off, LCD off, KBD off
 * The brightness level will be set by the display_timer()
 * function.
 */
void
display_change_brightness(int op)
{
	struct moddata_display *base = &modbase_display;

	/* somebody might have changed the brightness level directly so
	 * check if we are still synchron here
	 */
	display_sync_lcdbrightness ();
	
	if (((op == OP_DIM_RECOVER) && (base->flags.status == STATUS_NORMAL)) ||
	     ((op == OP_DIM_LIGHT) && (base->flags.status != STATUS_NORMAL)) ||
	     ((op == OP_DIM_OFF) && (base->flags.status == STATUS_OFF)))
		return;

	/* if a backlight controller is not available try to dim to
	 * complete darkness in hope the framebuffer device is able
	 * to switch the backlight off. The framebuffer option must
	 * be configured accordingly to make this work.
	 */
	if ((base->flags.dimfullydark || base->flags.nobacklight) && op == OP_DIM_LIGHT)
		op = OP_DIM_OFF;

	switch (op) {
	case OP_DIM_LIGHT:
		base->lcdlight.backup = base->lcdlight.current;
		/* if current LCD brightness level is 0 then let it
		 *  as it is because it is user's will */
		if (base->lcdlight.current > LCD_BRIGHTNESS_OFF)
			base->lcdlight.target = LCD_BRIGHTNESS_MIN;
		base->kbdlight.backup = base->kbdlight.current;
		base->kbdlight.target = KBD_BRIGHTNESS_OFF;
		base->flags.status = STATUS_DIMMED;
		break;
	case OP_DIM_OFF:
		if (base->flags.status != STATUS_DIMMED) {
			base->lcdlight.backup = base->lcdlight.current;
			base->kbdlight.backup = base->kbdlight.current;
		}
		base->lcdlight.target = LCD_BRIGHTNESS_OFF;
		base->kbdlight.target = KBD_BRIGHTNESS_OFF;
		base->flags.status = STATUS_OFF;
		break;
	case OP_DIM_RECOVER:
		base->lcdlight.target = base->lcdlight.backup;
		/* don't recover zero display brightness
		 * set to minimum brightness instead */
		if (base->lcdlight.target == LCD_BRIGHTNESS_OFF)
			base->lcdlight.target = LCD_BRIGHTNESS_MIN;
		base->kbdlight.target = base->kbdlight.backup;
		base->flags.status = STATUS_NORMAL;
		break;
	}
	display_set_lcdbrightness(base->lcdlight.target);
	display_set_kbdbrightness(base->kbdlight.target);
}

void
display_framebuffer (int on)
{
	struct moddata_display *base = &modbase_display;
	int fd = -1, err;

	if (base->flags.ctrl_fb) {
		if ((fd = open(base->fbdev, O_RDWR)) >= 0) {    /* open framebuffer device */
			err = ioctl(fd, FBIOBLANK, on ? 0 : VESA_POWERDOWN + 1);
//			print_msg (PBB_INFO, "Framebuffer on: %d, error: %d\n", !on, err);
			close (fd);
		} else
			print_msg (PBB_ERR, _("Can't open framebuffer device '%s'.\n"), base->fbdev);
	}
}

void
display_sync_lcdbrightness (void)
{
	struct moddata_display *base = &modbase_display;
	int level;

	level = process_queue_single (QUERYQUEUE, TAG_BACKLIGHTLEVEL, -1);
	if (level != base->lcdlight.current) {
		base->flags.status = STATUS_NORMAL;
		if (level != -1) {
			/* Somebody else has changed the LCD brightness
			 * so sync our system. */
			base->lcdlight.current  = level;
			base->lcdlight.target   = level;
			base->flags.nobacklight = 0;
		} else {
			/* no backlight controller available */
			base->lcdlight.current  = base->lcdlight.max;
			base->lcdlight.target   = base->lcdlight.max;
			base->flags.nobacklight = 1;
		}
	}
}

int
display_switchmirror ()
{
	struct moddata_display *base = &modbase_display;
	unsigned long value;
	int fd, rc = -1;
	
	if ((fd = open(base->fbdev, O_RDWR)) >= 0) {    /* open framebuffer device */
		if (ioctl(fd, FBIO_ATY128_GET_MIRROR, &value) == 0) {
			value ^= ATY_MIRROR_CRT_ON;
			ioctl(fd, FBIO_ATY128_SET_MIRROR, &value);
			rc = value & ATY_MIRROR_CRT_ON ? 1 : 0;
		} else if (ioctl(fd, FBIO_RADEON_GET_MIRROR, &value) == 0) {
			value ^= ATY_RADEON_CRT_ON;
			ioctl(fd, FBIO_RADEON_SET_MIRROR, &value);
			rc = value & ATY_RADEON_CRT_ON ? 1 : 0;
		}				
		close (fd);
	} else
		print_msg (PBB_ERR, _("Can't open framebuffer device '%s'.\n"), base->fbdev);
	return rc;
}

