#ifndef INCLUDE_INIT_H
#define INCLUDE_INIT_H
/* ----------------------------------------------------------------------------
 * init.h
 * prototypes and definitions for init.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <signal.h>
#include <pbbipc.h>

#include "mixer.h"
#include "backlight.h"
#include "serveripc.h"
#include "adbpmu.h"

/* Standard gettext macros */
#ifdef ENABLE_NLS
#  include <libintl.h>
#  undef _
#  define _(String) dgettext (PACKAGE, String)
#  ifdef gettext_noop
#    define N_(String) gettext_noop (String)
#  else
#    define N_(String) (String)
#  endif
#else
#  define textdomain(String) (String)
#  define gettext(String) (String)
#  define dgettext(Domain,Message) (Message)
#  define dcgettext(Domain,Message,Type) (Message)
#  define bindtextdomain(Domain,Directory) (Domain)
#  define _(String) (String)
#  define N_(String) (String)
#endif

#define DEFAULT_PMU		"/dev/pmu"
#define DEFAULT_ADB		"/dev/adb"
#define DEFAULT_MIXER	"/dev/mixer"
#define DEFAULT_CDROM	"/dev/cdrom"

/* testtypes for check_devorfile() */
#define TYPE_FILE			0
#define TYPE_BLKDEV		1
#define TYPE_CHARDEV	2

/* short options for optarg */

#define ARG_ALL			"hvsp:a:m:c:denB:C:V:W:M:E:"
#define ARG_HELP			'h'
#define ARG_VERSION		'v'
#define ARG_SAVE			's'     /* this option delays mixer setup to save power */
#define ARG_PMU			'p'
#define ARG_ADB			'a'
#define ARG_MIXER		'm'
#define ARG_CDROM		'c'
#define ARG_EJECTDELAY	'e'   /* this option delays the eject key reaction */
#define ARG_NOSLEEP		'n'   /* to disable entering sleep mode if idle */
#define ARG_DETACH		'd'
#define ARG_KEYBUP		'B'
#define ARG_KEYBDN		'C'
#define ARG_KEYVUP		'V'
#define ARG_KEYVDN		'W'
#define ARG_KEYMUTE		'M'
#define ARG_KEYEJECT		'E'

struct bits {
	unsigned int child:1;        /* =1, if this is a child process */
	unsigned int mixer_delayed:1;     /* = 1, then the mixer would be initialized later on demand*/
	unsigned int eject_delayed:1;    /* = 1, then the eject CD key have to pressed longer to react */
	unsigned int dosleep:1;            /* = 1, then the computer will enter sleepmode if idle */
	unsigned int shift:1;
	unsigned int ctrl:1;
	unsigned int alt:1;
	unsigned int :0;
};

struct delayed_jobs {
	unsigned int set_tpmode:1;
	unsigned int goto_sleep:1;
	unsigned int :0;
};

struct init {
	char *prgname;		/* programname without any leading path */
	char *pmudev;			/* pathname of the PMU device */
	char *adbdev;			/* pathname of the ADB device */
	char *mixerdev;		/* pathname of the mixer device */
	char *cdromdev;		/* pathname of the cdrom device */
	int fd_keybev;			/* filehandle of the keyboard event device */
	int fd_buttonev;		/* filehandle of the button event device */
	int fd_mouse;			/* filehandle of mouse event device */
	int fd_pmu;			/* filehandle of the PMU device */
	int sleeptime;					/* time to go to bed */
	struct msgport_data mp_data;	/* definitions for IPC message handling */
	struct sound_data sd_data;		/* definitions for sound management */
	struct adbpmu_data pmu_data;	/* definitions to handle PMU events */
	struct backlight_data b_data;		/* definitions to handle backlight */
	struct bits flags;
	int lastkey;				/* last key pressed */
	unsigned short keybrightup;	/* keycodes for controls */
	unsigned short keybrightdn;
	unsigned short keyvolup;
	unsigned short keyvoldn;
	unsigned short keymute;
	unsigned short keyejectcd;
	struct delayed_jobs do_later;
	int trackpad_mode;
	char *errsource;		/* last  error source */
	int lasterrno;			/* last errno of file operations */
};

/* prototypes */
int prg_init(struct init *md);
int prg_cleanup(struct init *md, int err);
int install_sighandler(void (*sighandler) (int signum));
void print_error_message(struct init *md, int err);
int evaluate_args(struct init *md, int argc, char *argv[]);
int check_devorfile(char *file, int type);
void init_init(struct init *md);
void print_error(int daemon, char *msg, char *arg0, char *arg1);

#endif    /* INCLUDE_INIT_H */
