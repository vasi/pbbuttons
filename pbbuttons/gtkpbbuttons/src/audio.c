/* ----------------------------------------------------------------------------
 * audio.c
 * funtions for play audio samples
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

#ifdef HAVE_SOUND

#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <malloc.h>
#include <linux/soundcard.h>
#include <audiofile.h>
#include <time.h>

#include "audio.h"
#include "errorcodes.h"

int load_sample (struct dspdata *dsp, char *samplename)
{
	AFfilehandle affd;     /* filehandle for soundfile from libaudiofile */
	AFframecount framecount;
	int ret = -1;
	int dummy, channels, byteorder, framesize, precision;

	if ((affd = afOpenFile(samplename, "r", 0))) {
		afGetVirtualSampleFormat(affd, AF_DEFAULT_TRACK, &dummy, &precision);
		channels = afGetVirtualChannels(affd, AF_DEFAULT_TRACK);
		byteorder = afGetVirtualByteOrder(affd, AF_DEFAULT_TRACK);
		framesize = (int) afGetVirtualFrameSize(affd, AF_DEFAULT_TRACK, 0);
		framecount = afGetFrameCount(affd, AF_DEFAULT_TRACK);
		dsp->speed = (int) afGetRate(affd, AF_DEFAULT_TRACK);

		ret = 0;
		if (channels <= 2) {
			dsp->stereo = (channels == 2);
		} else
			ret = -1;
		if (precision == 8)
			dsp->format = AFMT_U8;
		else if (precision == 16) {
			if (byteorder == AF_BYTEORDER_LITTLEENDIAN)
				dsp->format = AFMT_S16_LE;
			else
				dsp->format = AFMT_S16_BE;
		} else
			ret = -1;

		if (ret == 0) {
			dsp->audiodatalen = framecount * framesize;
			if ((dsp->audiodata = (char *) malloc(dsp->audiodatalen))) {
				if ((afReadFrames(affd, AF_DEFAULT_TRACK, dsp->audiodata, framecount)) != framecount) {
					free(dsp->audiodata);
					dsp->audiodata = NULL;
					ret = -1;
				}
			}
		}
		afCloseFile(affd);
	}
	return ret;
}

void cleanup_audio(struct dspdata *dsp)
{
	if (dsp->audiodata) {
		pthread_mutex_destroy(&dsp->mutex);
		pthread_cond_destroy(&dsp->cond);
		free(dsp->audiodata);
		dsp->audiodata = NULL;
	}
}

/* This function ist the sound playing thread. */
void *play_sample (void *arg)
{
	struct dspdata *dsp = (struct dspdata *) arg;
	int fd = -1, err = -1;
	int playlen, t;
	char *playptr;

	dsp->playbeep = 0;
	if (dsp->audiodata) {
		for (;;) {
			if (dsp->playbeep == 0) {
				pthread_mutex_lock(&dsp->mutex);
				pthread_cond_wait(&dsp->cond, &dsp->mutex);
				pthread_mutex_unlock(&dsp->mutex);
			}
			dsp->playbeep = 0;
			if (fd == -1)
				if ((fd = open(dsp->audiodev, O_WRONLY, 0)) > 0)
					if ((err = ioctl(fd, SNDCTL_DSP_RESET, 0)) == 0)
						if ((err = ioctl(fd, SNDCTL_DSP_SETFMT, &dsp->format)) == 0)
							if ((err = ioctl(fd, SNDCTL_DSP_STEREO, &dsp->stereo)) == 0)
								err = ioctl(fd, SNDCTL_DSP_SPEED, &dsp->speed);

			if (err == 0) {
				playptr = dsp->audiodata;
				playlen = dsp->audiodatalen;
				do {
					t = playlen < dsp->maxblocksize ? playlen : dsp->maxblocksize;
					if (write(fd, playptr, t) != t) {
						break;
					}
					playptr += t; playlen -= t;
				} while (playlen > 0);

				if (dsp->playbeep == 0) {      /* no other request received? */
					close(fd);                      /* ok, then close the audio device */
					fd = -1;
				} else
					ioctl(fd, SNDCTL_DSP_SYNC, 0);     /* clear audio buffer */

				/* Closing or syncing the alsa 0.5 awacs sounddriver causes the
				   speakers to crackle. We can't do anything against that because
				   it is a problem in the reset routine of the alsa sounddrivers.
				   There is no problem wirh the kernel OSS sounddriver. */
			}
		}
	}
	pthread_exit(NULL);
}

/* This function wakes the sound playing thread to do a beep. If the audio subsystem
   is disabled (dsp->audiodate = NULL) it does nothing. */
void trigger_beep(struct dspdata *dsp)
{
	if (dsp->audiodata) {                              /* audio subsystem active and valid? */
		pthread_mutex_lock(&dsp->mutex);   /* ok, give me one ping */
		dsp->playbeep = 1;
		pthread_cond_signal(&dsp->cond);
		pthread_mutex_unlock(&dsp->mutex);
	}
}

/* This function sets up the sound playing thread. To work properly the sample
    must already be loaded and therefor the dsp->audiodata be correctly initialized.
    It starts the thread or if an error occur cleans up all the audio stuff */
int init_sound_thread(struct dspdata *dsp)
{
	pthread_attr_t attr;
	int fd, err;

	dsp->maxblocksize = 0;
	dsp->thread = 0;
	pthread_mutex_init(&dsp->mutex, NULL);
	pthread_cond_init (&dsp->cond, NULL);
	if ((fd = open(dsp->audiodev, O_WRONLY, 0)) > 0)
		if ((err = ioctl(fd, SNDCTL_DSP_GETBLKSIZE, &dsp->maxblocksize)) == 0) {
			if (dsp->maxblocksize > 32768)
				dsp->maxblocksize = 32768;       /* limit blocksize */
			close(fd);
			pthread_attr_init(&attr);
			pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
			err = pthread_create(&dsp->thread, &attr, play_sample, (void *) dsp);
			pthread_attr_destroy(&attr);
			if (err == 0)
				return ERR_OK;
		}
	cleanup_audio(dsp);
	return ERR_NOAUDIO;
}

#endif
