/* ----------------------------------------------------------------------------
 * event.c
 * code to handle events through the event device
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <linux/pmu.h>
#include <linux/input.h>
#include <pbbipc.h>

#include "init.h"
#include "event.h"
#include "backlight.h"
#include "serveripc.h"
#include "configfile.h"
#include "tcp.h"

void handle_keyb_event(struct init *md, int fd)
{
	struct input_event inp;
	if (read(fd, &inp, sizeof(inp)) == sizeof(inp))
		if (setup_modifier(md, inp.code, inp.value) == NO_MODIFIER)
			evaluatekeys(md, inp.code, inp.value);
}

void handle_button_event(struct init *md, int fd)
{
	struct input_event inp;
	if (read(fd, &inp, sizeof(inp)) == sizeof(inp))
		evaluatekeys(md, inp.code, inp.value);
}

void handle_mouse_event(struct init *md, int fd)
{
	struct input_event inp;
	read(fd, &inp, sizeof(inp));
}

int open_eventdev(short id, short mask)
{
	int i;
	int fd_tmp = -1;
	char filename[20];
	short ids[4];

	for (i = 0; i < 32; i++) {
		sprintf(filename, "/dev/input/event%d", i);
		fd_tmp = open(filename, O_RDONLY);
		if (fd_tmp >= 0) {
			ioctl(fd_tmp, EVIOCGID, ids);
			if ((ids[2] & mask) == id)
				break;
			close(fd_tmp);
			fd_tmp = -1;
		}
	}
	return fd_tmp;
}

int setup_modifier(struct init *md, unsigned short code, unsigned int value)
{
	if (value > 1) value = 1;   /* key repeated = pressed */
	switch (code)
	{
		case KEY_RIGHTSHIFT:
		case KEY_LEFTSHIFT:
			md->flags.shift = value;
			break;
		case KEY_RIGHTCTRL:
		case KEY_LEFTCTRL:
			md->flags.ctrl = value;
			break;
		case KEY_RIGHTALT:
		case KEY_LEFTALT:
			md->flags.alt = value;
			break;
		default:
			return NO_MODIFIER;
	}
	return MODIFIER;
}

void evaluatekeys(struct init *md, unsigned short code, unsigned int value)
{
	static int sleepkeydelay = 0;
	static int ejectkeydelay = 0;
	int mod = (md->flags.ctrl << 2) | (md->flags.alt << 1) | (md->flags.shift << 0);
	int level, volume;
	char command[60];

	if (value) {
		md->lastkey = code;
		if ((code == md->keybrightup) && ((mod & ~MOD_SHIFT) == md->modbrightup)) {
			level = change_backlight_level(&md->b_data, md->flags.shift ? OP_BRIGHTNESS_MAX : OP_BRIGHTNESS_UP);
			distribute_to_clients(&md->mp_data, DISPLAYBRIGHTNESS, level);
		} else if ((code == md->keybrightdn) && ((mod & ~MOD_SHIFT) == md->modbrightdn)) {
			level = change_backlight_level(&md->b_data, md->flags.shift ? OP_BRIGHTNESS_MIN : OP_BRIGHTNESS_DOWN);
			distribute_to_clients(&md->mp_data, DISPLAYBRIGHTNESS, level);
		} else if ((code == md->keyvolup) && ((mod & ~MOD_SHIFT) == md->modvolup)) {
			volume = increment_master_volume(&md->sd_data, md->flags.shift ? +10 : +1);
			set_slaves_volume(&md->sd_data);
			distribute_to_clients(&md->mp_data, DISPLAYVOLUME, volume);
		} else if ((code == md->keyvoldn) && ((mod & ~MOD_SHIFT) == md->modvoldn)) {
			volume = increment_master_volume(&md->sd_data, md->flags.shift ? -10 : -1);
			set_slaves_volume(&md->sd_data);
			distribute_to_clients(&md->mp_data, DISPLAYVOLUME, volume);
		} else if ((code == md->keymute) && (mod == md->modmute) && (value == 1)) {
			volume = increment_master_volume(&md->sd_data, 0);
			set_slaves_volume(&md->sd_data);
			distribute_to_clients(&md->mp_data, md->sd_data.mute ? DISPLAYMUTE : DISPLAYVOLUME, volume);
		} else if ((code == md->keyejectcd) && (mod == md->modejectcd)) {
			if ((md->flags.eject_delayed == 0) || (keydelay(&ejectkeydelay, value, 5))) {
				sprintf(command, "eject %.50s", md->cdromdev);
				system(command);
				ejectkeydelay = -1;
			}
		} else if ((code == md->keysnooze) && (mod == md->modsnooze)) {
			if ((md->flags.snooze_delayed == 0) || (keydelay(&sleepkeydelay, value, 5))) {
				md->do_later.goto_sleep = 1;
				sleepkeydelay = -1;
				distribute_to_clients(&md->mp_data, SLEEPWARNING, 0);
			}
		} else if ((code == md->keytpmodeup) && (mod == md->modtpmodeup) && (value == 1)) {
			md->trackpad_mode = (md->trackpad_mode + 1) & 3;
			md->do_later.set_tpmode = 1;
			distribute_to_clients(&md->mp_data, DISPLAYTPMODE, md->trackpad_mode);
		} else if ((code == md->keytpmodedn) && (mod == md->modtpmodedn) && (value == 1)) {
			md->trackpad_mode = (md->trackpad_mode - 1) & 3;
			md->do_later.set_tpmode = 1;
			distribute_to_clients(&md->mp_data, DISPLAYTPMODE, md->trackpad_mode);
		}
	} else
		md->lastkey = 0;
}

int keydelay (int *var, int value, int count)
{
	if (value == 2) {
		if (*var >= 0) {
			(*var)++;
			if (*var > count)
				return 1;
		}
	} else
		*var = 0;
	return 0;
}

/* This function was created to do jobs, that can't be done immedeately, because of
    collisions with the kernel. The problem here I think is someting with the input driver.
    If a key, preferable a modifier key, is pressed during the machine enters sleep
    mode, the input driver is confused after wakeup.Mostly he thinks the modifier key
    is still pressed and can't be convinced that it is not so.
    Therefore we wait until the user has released any key to do such partially
    dangerous jobs. */
void do_delayed_jobs(struct init *md)
{
	int useractive;
	useractive = (md->flags.ctrl << 2) | (md->flags.alt << 1) | (md->flags.shift << 0) | md->lastkey;

	if (useractive == 0) {
		if (md->do_later.set_tpmode == 1) {
			md->do_later.set_tpmode = 0;
			trackpad_set_config(md->pmu_data.fd, md->trackpad_mode);
		} else if (md->do_later.goto_sleep == 1) {
			md->do_later.goto_sleep = 0;
			if (md->flags.blank_screen == 1)
				change_backlight_level(&md->b_data, OP_DIM_OFF);
			else if (md->flags.sleep_supported == 1)
				activate_sleepmode(md);
		} else if (md->do_later.set_kbdmode == 1) {
			md->do_later.set_kbdmode = 0;
			keyboard_set_config(md->pmu_data.fd, md->keyboard_mode);
		}
	}
}

void is_sleepy(struct init *md, int op)
{
	static int cnt = 10;
	int n;

	if (md->flags.dosleep) {
		n = (TIME_SLEEP - md->sleeptime) / 100;       /* time left in seconds */
		if ((n <= 5) && (n > 0))
			if (--cnt == 0) {
				distribute_to_clients(&md->mp_data, SLEEPWARNING, n);
				cnt = 10;
			}
	}

	switch (op) {
	case OP_SLEEP:
		if (md->sleeptime > TIME_SLEEP) {         /* are we very sleepy? */
			md->sleeptime = TIME_SLEEP;
			if (md->flags.dosleep) {               /* does the user wants us to sleep? */
				if (md->flags.blank_screen == 1)    /* user wants screen blank instead of sleep ? */
					change_backlight_level(&md->b_data, OP_DIM_OFF);    /* yes, then switch display off */
				else if (md->flags.sleep_supported == 1) {
					activate_sleepmode(md);                                   /* otherwise go to bed and sleep well */
					change_backlight_level(&md->b_data, OP_DIM_RECOVER);    /* recover brightness */
					md->sleeptime = 0;                                                             /* and reset timer */
				}
			}
		} else if (md->sleeptime > TIME_DOZY)            /* time to dim the display? */
			if (md->flags.dodim)                                     /* and not disabled */
				change_backlight_level(&md->b_data, OP_DIM_LIGHT);     /* then lets do it */
		md->sleeptime++;                                                                 /* increment timer */
		break;
	case OP_AWAKE:
		change_backlight_level(&md->b_data, OP_DIM_RECOVER);    /* recover brightness level */
		md->sleeptime = 0;							            /* reset timer */
		break;
	}
}

/* This function put the machine into sleep mode. It tries pmud first. If it was not
   available, it would go directly over the PMU.
   Very importent is, that no modifier key is pressed, when this function is called,
   because this would confuse the input driver after wakeup. This case is not
   fully avoided, because this function is not atomic and with some fast actions
   the user could bypass our security gate. */
void activate_sleepmode(struct init *md)
{
	char buf[35];
	int fd, port = 879;           /* pmud port */
	int kbdcfg, tpadcfg;

	sync();
	kbdcfg = keyboard_get_config(md->pmu_data.fd);

	if ((fd = tcp_open("localhost", "pmud", port)) < 0) {

		/* direct call will not provide all facilities pmud -> pwrctl does */
		print_error(md->flags.child, _("WARNING: PMUd not available, ask kernel for sleep mode directly.\n"), NULL, NULL);

		tpadcfg = trackpad_get_config(md->pmu_data.fd);
		ioctl(md->fd_pmu, PMU_IOC_SLEEP, 0);     /* returns after next awake */
		trackpad_set_config(md->pmu_data.fd, tpadcfg);
	} else {
		tcp_printf(fd, "sleep\n");

		/* read some bytes, in order to prevent pmud complaining about
		   dropped connections, before ever handling the 'sleep' command */

		tcp_printf(fd, "\n");
		sleep(6);                        /* give pmud time to snooze */
		tcp_read(fd, buf, sizeof(buf));
		tcp_close(fd);
	}
	keyboard_set_config(md->pmu_data.fd, kbdcfg);
}

/* This function handles incomming messages for the server */
void handle_messages (struct init *md)
{
	struct msgport_data *mpd = &md->mp_data;
	struct pbb_message msg;
	int cport, val;

	if ((get_message(mpd->server, 0, &msg)) == 0)
		switch (msg.code) {
		case REGISTERCLIENT:
			cport = msg.value;
			if ((register_client (mpd, cport)) == -1)      /* put client port into list */
				msg.code = REGFAILED;
			else
				msg.code = REGCONFIRMED;
			msg.value = 0;
			if ((put_message(cport, &msg)) != 0)     /* send confirmation or error */
				unregister_client(mpd, cport);        /* if not successful -> unregister */
			break;
		case UNREGISTERCLIENT:
			unregister_client (mpd, msg.value);     /* delete client port from list */
			break;
		case USETPADCONFIG:
			md->trackpad_mode = msg.value & 3;
			md->do_later.set_tpmode = 1;
			break;
		case RETURNTPADCONFIG:
			cport = msg.value;
			msg.code = USETPADCONFIG;
			msg.value = md->trackpad_mode;
			put_message(cport, &msg);		/* send answer */
			break;
		case USEKBDCONFIG:
			md->keyboard_mode = msg.value;
			md->do_later.set_kbdmode = 1;
			break;
		case RETURNKBDCONFIG:
			cport = msg.value;
			msg.code = USEKBDCONFIG;
			msg.value = md->keyboard_mode;
			put_message(cport, &msg);		/* send answer */
			break;
		case USEPBBCONFIG:
			md->flags.mixer_delayed = (msg.value >> PBBBIT_MIXERDELAY) & 1;
			md->flags.eject_delayed = (msg.value >> PBBBIT_EJECTDELAY) & 1;
			md->flags.snooze_delayed = (msg.value >> PBBBIT_SNOOZEDELAY) & 1;
			md->flags.dosleep = (msg.value >> PBBBIT_NOSLEEP) & 1;
			md->flags.blank_screen = (msg.value >> PBBBIT_BLANKSCREEN) & 1;
			md->flags.dodim = (msg.value >> PBBBIT_NODIM) & 1;
			break;
		case RETURNPBBCONFIG:
			cport = msg.value;
			msg.code = USEPBBCONFIG;
			msg.value = (md->flags.mixer_delayed << PBBBIT_MIXERDELAY) |
			                    (md->flags.eject_delayed << PBBBIT_EJECTDELAY) |
			                    (md->flags.snooze_delayed << PBBBIT_SNOOZEDELAY) |
			                    (md->flags.dosleep << PBBBIT_NOSLEEP) |
					    (md->flags.blank_screen << PBBBIT_BLANKSCREEN) |
					    (md->flags.dodim << PBBBIT_NODIM);
			put_message(cport, &msg);		/* send answer */
			break;
		case USEBRIGHTNESS:
			val = set_backlight_level(&md->b_data, msg.value);
			distribute_to_clients(&md->mp_data, DISPLAYBRIGHTNESS, val);
			break;
		case RETURNBRIGHTNESS:
			cport = msg.value;
			msg.code = USEBRIGHTNESS;
			msg.value = md->b_data.level;
			put_message(cport, &msg);		/* send answer */
			break;
		case USEVOLUME:
			val =  msg.value - md->sd_data.volume;
			if (val != 0) {
				val = increment_master_volume(&md->sd_data, val);
				set_slaves_volume(&md->sd_data);
				distribute_to_clients(&md->mp_data, md->sd_data.mute ? DISPLAYMUTE : DISPLAYVOLUME, val);
			}
			break;
		case RETURNVOLUME:
			cport = msg.value;
			msg.code = USEVOLUME;
			msg.value = md->sd_data.volume;
			put_message(cport, &msg);		/* send answer */
			break;
		case USEMUTE:
			val = increment_master_volume(&md->sd_data, 0);
			set_slaves_volume(&md->sd_data);
			distribute_to_clients(&md->mp_data, md->sd_data.mute ? DISPLAYMUTE : DISPLAYVOLUME, val);
			break;
		case RETURNMUTE:
			cport = msg.value;
			msg.code = USEMUTE;
			msg.value = md->sd_data.mute;
			put_message(cport, &msg);		/* send answer */
			break;
		case SAVECONFIG:
			if ((write_configfile(md)))
				print_error(md->flags.child, _("WARNING: Configfile '%s' could not be written.\n"), md->configfile, NULL);
			break;
		case GOTOSLEEP:
			if ((md->flags.sleep_supported == 1) && (md->flags.blank_screen == 0)) {
				md->do_later.goto_sleep = 1;
				distribute_to_clients(&md->mp_data, SLEEPWARNING, 0);
			}
			break;
		}
}
