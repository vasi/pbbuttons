#ifndef INCLUDE_AUDIO_H
#define INCLUDE_AUDIO_H
/* ----------------------------------------------------------------------------
 * audio.h
 * prototypes and definitions for audio.c.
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

#include <audiofile.h>

#define DEFAULT_AUDIO	"/dev/dsp"
#ifdef HAVE_SOUND
#  define DEFAULT_SAMPLE	PACKAGE_DATA_DIR "/sounds/ffft.wav"
#else
#  define DEFAULT_SAMPLE	"n/a"
#endif

struct dspdata {
	char *audiodata;	/* if NULL, the data fields of this structure must not be used */
	char *audiodev;		/* name of audio device */
	int audiodatalen;
	int playbeep;
	int format;
	int stereo;
	int speed;
	int maxblocksize;
	pthread_mutex_t mutex;
	pthread_cond_t cond;
	pthread_t thread;
};


/* prototypes */
int load_sample (struct dspdata *dsp, char *samplename);
void cleanup_audio(struct dspdata *dsp);
void *play_sample (void *arg);
void trigger_beep(struct dspdata *dsp);
int init_sound_thread(struct dspdata *dsp);

#endif    /* INCLUDE_AUDIO_H */
