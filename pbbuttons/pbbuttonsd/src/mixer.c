/* ----------------------------------------------------------------------------
 * mixer.c
 * code to control the mixer device
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/soundcard.h>

#include "mixer.h"
#include "errorcodes.h"

/* This function increases, decreases or mute/unmute sound channels. It opens
   the mixer devices as long as it is needed.The volume level is tracked internal
   and only syncronized time by time with the hardware volume level to take
   external mixer adjustments into account.If everything was alright the function
   would return the new volume level. If the mixer device could not be opened
   the function will return -1 without changing the internal volume level.
   If the mixer isn't already set up, this function will do it. */
int increment_master_volume(struct sound_data *sd, int increment)
{
	int volume = sd->volume;
	int fd;

	if (sd->init_partly != 0)               /* is mixer setup already completed? */
		if ((init_sound_data(sd, sd->mixerdev, 0)) != 0)  /* no, then do it now */
			return volume;                                           /* Oops, try it again later */

	if ((fd = open(sd->mixerdev, O_RDWR)) > 0) {     /* open mixer device */
		if ((volume = get_volume(fd, sd->master)) != -1) {
			if ((volume != 0) && (sd->mute))                 /* someone else increased volume? */
				sd->mute = 0;                                      /* so we can't stay muted. */
			if (sd->mute == 0)
			    if ((sd->volume < volume - VOLUME_FR)
				|| (sd->volume > volume + VOLUME_FR))  /* someone else changed volume */
					sd->volume = volume;               /* so we must sychonize our volume level */
		}
		volume = sd->volume + increment;
		if (volume > VOLUME_MAX)
			volume = VOLUME_MAX;
		if (volume < VOLUME_MIN)
			volume = VOLUME_MIN;
		if (increment != 0) {                        /* volume should be increased/decreased? */
			sd->volume = volume;            /* store new volume level */
			sd->mute = 0;                        /* unmute channels */
		} else {
			if (sd->mute == 0) {               /* channels not already muted? */
				volume = 0;
				sd->mute = 1;                /* channels are muted. */
			} else {
				volume = sd->volume;    /* set former volume level again */
				sd->mute = 0;                 /* unmute channels */
			}
		}
		set_volume(fd, sd->master, volume);
		close(fd);
	} else
		volume = -1;
	return volume;
}

/* This function sets the volume level of every slave to the same
    level as the master. If the mixer device couldn't be opened,
    nothing would be done. */
void set_slaves_volume(struct sound_data *sd)
{
	int volume = (sd->mute ? 0 : sd->volume);
	int n, fd;

	if ((fd = open(sd->mixerdev, O_RDWR)) > 0) {     /* open mixer device */
		for (n=0; n < COUNT_SLAVES; n++)
			if ((sd->devmask >> sd->slave[n] & 1) == 1)
				set_volume (fd, sd->slave[n], volume);
		close(fd);
	}
}

/* This function sets a channel's volume level */
int set_volume(int fd, int channel, int volume)
{
	volume += 256*volume;
	if (ioctl (fd, MIXER_WRITE(channel), &volume) >= 0)
		return (volume & 255);
	return -1;
}

/* This function asks the mixer for a channel's volume level
   It returns the average volume of the left and right channel */
int get_volume(int fd, int channel)
{
	int volume;
	if (ioctl (fd, MIXER_READ(channel), &volume) >= 0)
		return ((volume & 255) + ((volume >> 8) & 255)) >> 1;
	return -1;
}

/* This function asks the mixer which sound channels it supports */
int get_mixer_devmask(int fd)
{
	int devmask;
	if (ioctl(fd, SOUND_MIXER_READ_DEVMASK, &devmask) >= 0)
		return devmask;
	return -1;
}

/* This function initializes the sound master structure with default values.
    if the argument 'partly' = 1, then the mixer setup is done later on demand.
    Only parts of the structure would be initialized. */
int init_sound_data(struct sound_data *sd, char *mixerdev, int partly)
{
	int fd, rc = ERR_OK;

	sd->mixerdev = mixerdev;
	sd->master = SOUND_MIXER_VOLUME;
	sd->slave[0] = SOUND_MIXER_SPEAKER;
	sd->mute = 0;
	sd->devmask = 0;
	sd->volume = 0;

	if (partly == 0) {
		rc = ERR_NOMIXER;
		if ((fd = open(sd->mixerdev, O_RDWR)) > 0) {     /* open mixer device */
			rc = ERR_BADMIXER;
			if ((sd->devmask = get_mixer_devmask(fd)) != -1)
				if ((sd->volume = get_volume(fd, sd->master)) != -1)  {
					sd->init_partly = 0; /* mixer setup completed */
					rc = ERR_OK;
				}
			close(fd);
		}
	} else
		sd->init_partly = 1;   /* mixer control only partly initialized */
	return rc;
}



