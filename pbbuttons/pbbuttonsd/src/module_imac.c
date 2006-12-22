/**
 * @brief Hardware abstraction layer for Intel based MacBooks
 *
 * This module contains all hardware related functions for the new
 * intel based machines from Apple that are used by the high level
 * logic modules to do their job.
 *
 * This module is needed for all intel based Apple MacBooks.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation
 * (http://www.gnu.org/licenses/gpl.html)
 *
 * @file    src/module_imac.c
 * @author  Stefan Bruda <bruda@cs.ubishops.ca> 
 * @author  Matthias Grimm <matthias.grimm@users.sourceforge.net>
 */

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/io.h>

#include <pbb.h>

#include "gettext_macros.h"
#include "input_manager.h"
#include "class_config.h"
#include "module_imac.h"
#include "support.h"
#include "debug.h"

#define SECTION "MODULE IMAC"

#if defined(DEBUG) && SIMU_I386
unsigned char
inb (unsigned long from)
{
	return 0;
}

void
outb (unsigned char byte, unsigned long from)
{
}

int
ioperm (unsigned long from, unsigned long num, int turn_on)
{
	return 0;
}
#endif


static char *identity = "MacBook";

struct moddata_imac {
	int lcdfeedback;  /* correction factor for ambient light sensor */
#if defined(DEBUG) && SIMU_AMBIENT
	int ambient;
#endif
} modbase_imac;

/**
 * @brief Initalizes the module imac
 *
 * This function initializes the module imac. The data structure will
 * be initialized and the hardware status is read.
 *
 * Immideately after this initialisation the module is able to and 
 * will answer upon requests.
 *
 * @return  error code, zero if the module is ready to operate
 */
int
imac_init ()
{
	int val;

#if defined(DEBUG) && SIMU_AMBIENT
	base->ambient =  0;
#endif

	/* We have an Ambient light sensor in this MacBook, so we
	 * must measure the LCD feedback to this sensor in current
	 * state. To do this we switch the backlight off for a moment
	 * to measure the real ambient light level.
	 */
	val = process_queue_single (QUERYQUEUE, TAG_HW_BACKLIGHT, -1);
	imac_set_lcdbacklight (0);    /* measure LCD feedback */
	imac_set_lcdbacklight (val);  /* restore LCD backlight level */

	register_function (QUERYQUEUE, imac_query);
	register_function (CONFIGQUEUE, imac_configure);
	return 0;
}

/**
 * @brief  Frees all ressources allocated from module imac
 *
 * This function is usually called on program termination. It
 * frees all allocated ressources and closes all open file
 * handles.
 *
 * @return  always zero
 */
void
imac_exit ()
{
}

void
imac_query (struct tagitem *taglist)
{
	imac_handle_tags (MODE_QUERY, taglist);
}

void
imac_configure (struct tagitem *taglist)
{
	imac_handle_tags (MODE_CONFIG, taglist);
}

void
imac_handle_tags (int cfgure, struct tagitem *taglist)
{
	while (taglist->tag != TAG_END) {
		switch (taglist->tag) {
		case TAG_BACKLIGHTLEVEL:   /* private tag */
			if (cfgure)	imac_set_lcdbacklight (taglist->data);
			else		taglist->data = process_queue_single (QUERYQUEUE, TAG_HW_BACKLIGHT, -1);
			break;
		case TAG_IDENTITY:
			if (cfgure)	tagerror (taglist, E_NOWRITE);
			else		taglist->data = (long) identity;
			break;
		case TAG_AMBIENTLIGHT:
			if (cfgure)
#if defined(DEBUG) && SIMU_AMBIENT
				base->ambient = taglist->data;
#else
				tagerror (taglist, E_NOWRITE);
#endif
			else 
				taglist->data = getAmbient();
			break;
		case TAG_KEYBLIGHTLEVEL:   /* private tag */
			if (cfgure)
				setKBDIllumination (taglist->data);
			break;
		case TAG_KEYBLIGHTMAX:     /* private tag */
			if (cfgure)	;
			else		taglist->data = KEYBLIGHTMAX;
			break;
		case TAG_SYSINFOSLAVE:
			if (cfgure) ;
			else        taglist->data |= SYSINFO_PB_USB_KBD | SYSINFO_PB_USB_TPAD;
		}
		taglist++;
	}
}

/* -------------------------------  MISCELLANEOUS FUNCTIONS ----------------------------------- */

void
imac_set_lcdbacklight (int val)
{
	struct moddata_imac *base = &modbase_imac;
	int ambient;
	
	if (val == -1)   /* no backlight controller available */
		return;
	
	ambient = getRawAmbient () - base->lcdfeedback;
	process_queue_single (CONFIGQUEUE, TAG_HW_BACKLIGHT, val);
	base->lcdfeedback = val ? getRawAmbient () - ambient : 0;

#if defined(DEBUG) && LCDFEEDBACK
	ambient = getRawAmbient ();
	printf("LCD Level: %2d, Raw (%4d) - LCD Feedback (%4d) = Ambient (%4d or %2d%%)\n",
		val, ambient, base->lcdfeedback, ambient - base->lcdfeedback,
		getAmbient());
	fflush(stdout);
#endif
	return;
}

/* This function returns the a compensated ambient light sensor
 * value in percent. The reduce flickering through shadows or
 * spot lights at one of the sensors the sensor with the highest
 * value is choosen.
 */
int
getAmbient ()
{
	struct moddata_imac *base = &modbase_imac;
	int rc;

	/* ambientmax = 255 */
	rc = (getRawAmbient() - base->lcdfeedback) * 100 / 255;

	if (rc < 0)	  rc = 0;
	if (rc > 100) rc = 100;
	return rc;
}

int
getRawAmbient ()
{
	unsigned char buffer[6];
	unsigned int  left = 0, right = 0;

#if defined(DEBUG) && SIMU_AMBIENT
	struct moddata_imac *base = &modbase_imac;

	left = (base->ambient >> 8) & 0xFF;
	right = base->ambient & 0xFF;
#else
	if (ioperm(0x300, 0x304, 1) < 0)
		return -1;

	if (readSMCKey(SMC_LIGHT_SENSOR_LEFT_KEY, 6, buffer))
		left = buffer[2];
	if (readSMCKey(SMC_LIGHT_SENSOR_RIGHT_KEY, 6, buffer))
		right = buffer[2];
#endif
	return left > right ? left : right;
}

void
setKBDIllumination (unsigned short level)
{
	unsigned char buffer[2];

	if (ioperm(0x300, 0x304, 1) < 0)
		return;

	buffer[0] = level & 0xFF;
	buffer[1] = 0x00;
	writeSMCKey(SMC_BACKLIGHT_KEY, 2, buffer);	
}

/************************ Apple SMC interface *********************/
static struct timeval lasttv;
static struct timeval newtv;

void inline ssleep(const int usec) {
   gettimeofday(&lasttv, NULL);
   while (1) {
      gettimeofday(&newtv, NULL);
      if (((newtv.tv_usec - lasttv.tv_usec) + ((newtv.tv_sec - lasttv.tv_sec)*1000000)) > usec) {
         break;
      }
   }
}

unsigned char
get_status()
{
	return inb(0x304);
}

int
waitfree(char num)
{
	char c, pc = -1;
	int retry = 100;

	while (((c = get_status())&0x0F) != num && retry) {
		ssleep(10);
		retry--;
		if (pc != c) {
			pc = c;
		}
	}
	if (retry == 0) {
#if defined(DEBUG)
//		printf("Waitfree failed %x != %x.\n", c, num);
#endif
		return 0;
	}
	return 1;
}

int
writeSMCKey(char* key, char len, unsigned char* buffer)
{
	int i;

	outb(0x11, 0x304);
	if (!waitfree(0x0c)) return 0;
	
	for (i = 0; i < 4; i++) {
		outb(key[i], 0x300);
		if (!waitfree(0x04)) return 0;
	}

	outb(len, 0x300);
	for (i = 0; i < len; i++) {
		if (!waitfree(0x04)) return 0;
		outb(buffer[i], 0x300);
	}
	return 1;
}

int
readSMCKey(char* key, char len, unsigned char* buffer)
{
	int i;
	unsigned char c;

	outb(0x10, 0x304);
	if (!waitfree(0x0c)) return 0;
	
	for (i = 0; i < 4; i++) {
		outb(key[i], 0x300);
		if (!waitfree(0x04)) return 0;
	}

	outb(len, 0x300);

	for (i = 0; i < len; i++) {
		if (!waitfree(0x05)) return 0;
		c = inb(0x300);
		buffer[i] = c;
	}
	return 1;
}


