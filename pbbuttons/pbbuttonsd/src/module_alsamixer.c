/* --------------------------------------------------------------------------
 * module_alsamixer.c
 * code for the ALSA mixer module, controling volume levels
 *
 * Copyright 2004 John Steele Scott <toojays@toojays.net>
 * Copyright 2002 Matthias Grimm
 * Copyright 1999-2000 by Jaroslav Kysela <perex@suse.cz>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * -------------------------------------------------------------------------*/
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#ifdef WITH_ALSA

#include <alsa/asoundlib.h>
#include "pbbinput.h"

#include <pbb.h>

#include "gettext_macros.h"
#include "input_manager.h"
#include "module_alsamixer.h"
#include "module_ossmixer.h"
#include "support.h"

struct moddata_alsamixer {
	char *card;	 /* name of the soundcard (usually "default" is fine) */
	unsigned short keyvolup;
	unsigned short modvolup;
	unsigned short keyvoldn;
	unsigned short modvoldn;
	unsigned short keymute;
	unsigned short modmute;
	int init_complete;
	int mixer_delayed;
	int mute;
	long vol_min;		/* minimum volume ALSA allows master */
	long vol_max;		/* maximum volume ALSA allows master */
	snd_mixer_elem_t * master; /* master sound element */
} modbase_alsamixer;

static int
alsamixer_finish_init ()
{
	struct moddata_alsamixer *base = &modbase_alsamixer;
	snd_mixer_t *handle;
	snd_mixer_selem_id_t *sid;
	int err;

	/* setup mixer */
	if ((err = snd_mixer_selem_id_malloc (&sid))){
		print_error (_("ERROR: failed memory allocation: %s"), snd_strerror (err));
		return -1;
	}
	if ((err = snd_mixer_open (&handle, 0)) < 0) {
		print_error (_("ERROR: mixer open %s: %s"), base->card, snd_strerror (err));
		return -1;
	}
	if ((err = snd_mixer_attach (handle, base->card)) < 0) {
		print_error (_("ERROR: mixer attach %s: %s"), base->card, snd_strerror (err));
		snd_mixer_close (handle);
		return -1;
	}
	if ((err = snd_mixer_selem_register (handle, NULL, NULL)) < 0) {
		print_error (_("ERROR: mixer register: %s"), snd_strerror (err));
		snd_mixer_close (handle);
		return -1;
	}
	
	if ((err = snd_mixer_load (handle)) < 0) {
		print_error (_("ERROR: load %s: %s"), base->card, snd_strerror (err));
		snd_mixer_close (handle);
		return -1;
	}

	/* find "Master" element */
	for (base->master = snd_mixer_first_elem (handle); base->master; base->master = snd_mixer_elem_next (base->master)) {
		snd_mixer_selem_get_id (base->master, sid);
		if(strcmp (snd_mixer_selem_id_get_name (sid), "Master") == 0) {
			snd_mixer_selem_get_playback_volume_range (base->master, &base->vol_min, &base->vol_max);
			base->init_complete = 1;
			return 0;
		}
	}

	/* couldn't find element */
	print_error (_("ERROR: %s has no \"Master\" element"), base->card);
	return -1;
}

/* Converts an ALSA volume to a number in the range [0, +/-100]. This function
 * assumes that the mixer has already been setup successfully.
 */
static inline int
alsamixer_normalise_volume (long volume)
{
	long range;
	struct moddata_alsamixer *base = &modbase_alsamixer;

	range = base->vol_max - base->vol_min;
	return volume*100/range;
}

/* Converts a number in the range [0, +/-100] to an ALSA volume. This function
 * assumes that the mixer has already been setup successfully.
 */
static inline long
alsamixer_denormalise_volume (int volume)
{
	long range;
	struct moddata_alsamixer *base = &modbase_alsamixer;
	
	range = base->vol_max - base->vol_min;
	return volume*range/100;
}

/* Returns the average normalised volume across all channels of an element, or -1. */
static int
alsamixer_get_volume ()
{
	snd_mixer_selem_channel_id_t chn;
	long vol, vol_sum;
	int num_chn;
	struct moddata_alsamixer *base = &modbase_alsamixer;
	snd_mixer_elem_t * elem = base->master;

	vol_sum = num_chn = 0;
	
	if (base->init_complete == 0) /* is mixer setup already completed? */
		if ((alsamixer_finish_init ()) != 0) /* no, then do it now */
			return -1; /* Oops, try it again later */
				   
	if (snd_mixer_selem_has_playback_volume (elem)) {
		/* cycle through each playback channel of element */
		for (chn = 0; chn <= SND_MIXER_SCHN_LAST; chn++) {
			if (!snd_mixer_selem_has_playback_channel (elem, chn))
				continue;
			
			/* visit the channel */
			snd_mixer_selem_get_playback_volume (elem, chn, &vol);
			vol_sum += vol;
			num_chn++;
		}
	}

	return alsamixer_normalise_volume (vol_sum/num_chn);
}

static void
alsamixer_set_and_send (int increment)
{
	snd_mixer_selem_channel_id_t chn;
	long vol,  vol_sum, denormal_increment;
	int num_chn;
	struct moddata_alsamixer *base = &modbase_alsamixer;
	snd_mixer_elem_t * elem = base->master;

	vol_sum = 0;
	num_chn = 0;
	denormal_increment = alsamixer_denormalise_volume (increment);
	
	if (base->init_complete == 0) /* is mixer setup already completed? */
		if ((alsamixer_finish_init ()) != 0) /* no, then do it now */
			return;	/* Oops, try it again later */
				   
	if (snd_mixer_selem_has_playback_volume (elem)) {
		/* cycle through each playback channel of element */
		for (chn = 0; chn <= SND_MIXER_SCHN_LAST; chn++) {
			if (!snd_mixer_selem_has_playback_channel (elem, chn))
				continue;
			
			/* visit the channel */
			if (increment == 0) {
				/* toggle mute status (pbs is opposite of mute) */
				snd_mixer_selem_get_playback_switch (elem, chn, &base->mute);
				snd_mixer_selem_set_playback_switch (elem, chn, !base->mute);
				/* sum volume */
				snd_mixer_selem_get_playback_volume (elem, chn, &vol);
				vol_sum += vol;
				num_chn++;
			} else {
				/* increment/decrement volume */
				snd_mixer_selem_get_playback_volume (elem, chn, &vol);
				
				vol += denormal_increment;
				if (vol > base->vol_max)
					vol = base->vol_max;
				else if (vol < base->vol_min)
					vol = base->vol_min;
				snd_mixer_selem_set_playback_volume (elem, chn, vol);

				/* sum volume */
				vol_sum += vol;
				num_chn++;
			}
		}
	}

	if (base->mute) {
		singletag_to_clients (CHANGEVALUE, TAG_MUTE, 0);
	} else {
		vol = alsamixer_normalise_volume (vol_sum/num_chn);
		singletag_to_clients (CHANGEVALUE, TAG_VOLUME, vol);
	}
}

static int
alsamixer_handle_tags (int cfgure, struct tagitem *taglist)
{
	struct moddata_alsamixer *base = &modbase_alsamixer;
	int volume_delta, rc;
	rc = 0;

	while (taglist->tag != TAG_END) {
		switch (taglist->tag) {
		case TAG_VOLUME:
			if (cfgure) {
				volume_delta = taglist->data - alsamixer_get_volume ();
				if (volume_delta != 0)
					alsamixer_set_and_send (volume_delta);
			} else
				taglist->data = alsamixer_get_volume ();
			break;
		case TAG_MUTE:
			if (cfgure) {
				if (base->mute != taglist->data)
					alsamixer_set_and_send (0);
			} else
				taglist->data = base->mute;
			break;
		case TAG_MIXERDEVICE:
			if (cfgure) {
				char * cardname = (char *) taglist->data;
				if (strlen (cardname) < STDBUFFERLEN)
					strncpy (base->card, cardname, STDBUFFERLEN);
				else
					rc = tagerror (taglist, E_BUFOVL);
			} else
				taglist->data = (long) base->card;
			break;
		case TAG_VOLUMEUPKEY:
			if (cfgure)	base->keyvolup = taglist->data;
			else		taglist->data = base->keyvolup;
			break;
		case TAG_VOLUMEUPMOD:
			if (cfgure)	base->modvolup = taglist->data;
			else		taglist->data = base->modvolup;
			break;
		case TAG_VOLUMEDOWNKEY:
			if (cfgure)	base->keyvoldn = taglist->data;
			else		taglist->data = base->keyvoldn;
			break;
		case TAG_VOLUMEDOWNMOD:
			if (cfgure)	base->modvoldn = taglist->data;
			else		taglist->data = base->modvoldn;
			break;
		case TAG_MUTEKEY:
			if (cfgure)	base->keymute = taglist->data;
			else		taglist->data = base->keymute;
			break;
		case TAG_MUTEMOD:
			if (cfgure)	base->modmute = taglist->data;
			else		taglist->data = base->modmute;
			break;
		case TAG_MIXERINITDELAY:
			if (cfgure)	base->mixer_delayed  = taglist->data;
			else		taglist->data = base->mixer_delayed;
			break;
		case TAG_SOUNDSYSTEM:
			if (cfgure)	tagerror (taglist, E_NOWRITE);
			else 		taglist->data = SOUNDSYSTEM_ALSA;
			break;
		}
		taglist++;
	}
	return rc;
}

int
alsamixer_init (struct tagitem *taglist)
{
	struct moddata_alsamixer *base = &modbase_alsamixer;
	static char devbuffer_mixer[STDBUFFERLEN];
	char *cardname;
	int rc;

	base->card		= devbuffer_mixer;
	base->keyvolup		= KEY_VOLUMEUP;
	base->modvolup		= MOD_NONE;
	base->keyvoldn		= KEY_VOLUMEDOWN;
	base->modvoldn		= MOD_NONE;
	base->keymute		= KEY_MUTE;
	base->modmute		= MOD_NONE;
	base->mixer_delayed = 0;
	base->init_complete = 0;

#ifdef WITH_OSS
	if ((tagfind (taglist, TAG_SOUNDSYSTEM, SOUNDSYSTEM_OSS)) != SOUNDSYSTEM_ALSA)
		return 0;  /* sorry, OSS was choosen */
#endif
	
	cardname = (char *) tagfind (taglist, TAG_MIXERDEVICE, (long) "default");
	if (strlen (cardname) < STDBUFFERLEN)
		strncpy (base->card, cardname, STDBUFFERLEN);
	else
		return  E_BUFOVL;

	if ((base->mixer_delayed = tagfind (taglist, TAG_MIXERINITDELAY, 0)) == 0) {
		alsamixer_finish_init ();
	} else {
		/* can't set volume with only partly initialized mixer */
		tagskip (taglist, TAG_VOLUME);
		tagskip (taglist, TAG_MUTE);
	}

	if ((rc = alsamixer_handle_tags (MODE_CONFIG, taglist)))
		return rc;

	register_function (KBDQUEUE, alsamixer_keyboard);
	register_function (QUERYQUEUE, alsamixer_query);
	register_function (CONFIGQUEUE, alsamixer_configure);
	return 0;
}

int
alsamixer_exit ()
{
	return 0;
}

void
alsamixer_keyboard (struct tagitem *taglist)
{
	struct moddata_alsamixer *base = &modbase_alsamixer;
	int code, value, mod, step;

	code = (int) tagfind (taglist, TAG_KEYCODE, 0);
	value = (int) tagfind (taglist, TAG_KEYREPEAT, 0);
	mod = (int) tagfind (taglist, TAG_MODIFIER, 0);

	if (value) {
		if ((code == base->keyvolup) && ((mod & ~MOD_SHIFT) == base->modvolup)) {
			step = (mod & MOD_SHIFT) ? +10 : +1;
		} else if ((code == base->keyvoldn) && ((mod & ~MOD_SHIFT) == base->modvoldn)) {
			step = (mod & MOD_SHIFT) ? -10 : -1;
		} else if ((code == base->keymute) && (mod == base->modmute) && (value == 1)) {
			step = 0;
		} else return;

		alsamixer_set_and_send(step);
	}
}

void
alsamixer_query (struct tagitem *taglist)
{
	alsamixer_handle_tags (MODE_QUERY, taglist);
}

void
alsamixer_configure (struct tagitem *taglist)
{
	alsamixer_handle_tags (MODE_CONFIG, taglist);
}

#endif /* WITH_ALSA */
