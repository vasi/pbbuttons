#ifndef INCLUDE_MIXER_H
#define INCLUDE_MIXER_H
/* ----------------------------------------------------------------------------
 * mixer.h
 * prototypes and definitions for mixer.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#define VOLUME_MAX		100
#define VOLUME_MIN		0
#define VOLUME_FR		6      /* volume failure range defines */
                                                        /* how wide the hardware volume level */
							/* is allowed to jitter without adjustment */

#define COUNT_SLAVES	1

struct sound_data {
	char *mixerdev;	/* name of the mixer device */
	int init_partly;		/* if 1, then this structure  */
	int devmask;		/* supported channels */
	int volume;		/* last volume set */
	int mute;			/* channels muted ? */
	int master;					/* master sound channel */
	int slave[COUNT_SLAVES];		/* array of slave sound channels */
};

/* prototypes */
int increment_master_volume(struct sound_data *sd, int increment);
void set_slaves_volume(struct sound_data *sd);
int set_volume(int fd, int channel, int volume);
int get_volume(int fd, int channel);
int get_mixer_devmask(int fd);
int init_sound_data(struct sound_data *sd, char *mixerdev, int partly);

#endif    /* INCLUDE_MIXER_H */
