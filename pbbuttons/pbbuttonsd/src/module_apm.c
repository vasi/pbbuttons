/* --------------------------------------------------------------------------
 * module_apm.c
 * hardware dependent module for APM (Advanced Power Management)
 *
 * Copyright 2004 Matthias Grimm
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * -------------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif
#include "systems.h"

#ifdef WITH_MODULE_APM

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/apm_bios.h>

#include <pbb.h>

#include "gettext_macros.h"
#include "input_manager.h"
#include "module_apm.h"
#include "support.h"
#include "debug.h"

struct moddata_apm {
	char *apmdev;    /* pathname of the APM device */
	int fd_apm;      /* filehandle of the APM device */

	struct modflags_apm flags;

	int charge;      /* current battery charge in percent */
	int timeleft;    /* time until battery runs out of fuel. */

	int batlog_mode;
	int batlog_cycle;
} modbase_apm;

int
apm_init (struct tagitem *taglist)
{
	struct moddata_apm *base = &modbase_apm;
	static char devbuffer_apm[STDBUFFERLEN];
	char *devname;
	int val, rc;

	base->apmdev		= devbuffer_apm;
	base->fd_apm		= -1;
	base->flags.sleepsupported = 0;  /* sleep not supported by default */
	base->flags.goto_sleep  = 0;           

	base->batlog_mode	= BATLOG_NONE;  /* no batlog */
	base->batlog_cycle	= -1;         /* cycle invalid */
	base->timeleft          = -1;

	devname = (char *) tagfind (taglist, TAG_ADBDEVICE, (long) DEFAULT_ADB);
	if ((rc = copy_path (devname, base->apmdev, TYPE_CHARDEV, CPFLG_NONE)) == 0) {
		if ((base->fd_apm = open(base->apmdev, O_RDWR)) < 0) {
			print_error(_("ERROR: Can't open APM device %s: %s\n"), devname, strerror(errno));
			return E_OPEN;
		}
	} else return rc;

	ioctl(base->fd_pmu, PMU_IOC_CAN_SLEEP, &val);
	base->flags.sleepsupported = val == 1 ? 1 : 0; /* check if sleep is supported on this system */
	pmac_update_batteryinfo (val);
	
	if ((rc = apm_handle_tags (MODE_CONFIG, taglist))) /* interprete configfile */
		return rc;         /* critcal error occured, abort program */

	if ((register_inputhandler (dup(base->fd_pmu), apm_event_handler)) < 0)
		print_error(_("WARNING: Can't install APM event handler. Some functionality may be missing.\n"));

	register_function (T100QUEUE, apm_timer);
	register_function (QUERYQUEUE, apm_query);
	register_function (CONFIGQUEUE, apm_configure);
	register_function (SECUREQUEUE, apm_secure);
	return 0;
}

int
apm_exit ()
{
	struct moddata_apm *base = &modbase_apm;

	batlog_save();            /* save batlog info to disc */
	if (base->fd_apm != -1)
		close (base->fd_apm); /* close APM device */

	return 0;
}

/* This function is called when the user is idle. That means no key is pressed */

void
apm_secure (struct tagitem *taglist)
{
	struct moddata_apm *base = &modbase_apm;
	int cf;
	
	if (base->flags.goto_sleep == 1) {
		base->flags.goto_sleep = 0;
		if (base->flags.sleepsupported) {
			batlog_save();
			process_queue_single (CONFIGQUEUE, TAG_PREPAREFORSLEEP, 0);
#ifdef WITH_PMUD
			activate_sleepmode ();
			cf = pmac_update_flags ();
#else
			do {
			    activate_sleepmode ();
			    cf = pmac_update_flags ();
			} while (cf != -1 && base->flags.coveropen == 0);
#endif
			base->timeleft = 7200;       /* reset time value so that the */
				/* filter approximate the real value from top. Otherwise */
				/* an errornous battery warnlevel could be sent to       */
				/* clients because the filtered value doesn't cross the */
				/* thresholds quick enough. This problem occours only  */
				/* after wakeup on battery after the battery had been */
				/* recharged during sleep.                           */
			pmac_update_batteryinfo (cf);
			process_queue_single (CONFIGQUEUE, TAG_WAKEUPFROMSLEEP, 0);
			base->batlog_cycle = batlog_setup();
		}
	}
}

void
apm_query (struct tagitem *taglist)
{
	apm_handle_tags (MODE_QUERY, taglist);
}

void
apm_configure (struct tagitem *taglist)
{
	apm_handle_tags (MODE_CONFIG, taglist);
}

int
apm_handle_tags (int cfgure, struct tagitem *taglist)
{
	struct moddata_apm *base = &modbase_apm;
	int err, rc = 0;

	while (taglist->tag != TAG_END) {
		switch (taglist->tag) {
		case TAG_APMDEVICE:
			if (cfgure) {
				if ((err = copy_path ((char *) taglist->data, base->apmdev, TYPE_CHARDEV, CPFLG_NONE)))
					rc = tagerror (taglist, err);
			} else
				taglist->data = (long) base->apmdev;
			break;
		case TAG_BATLOG:
			if (cfgure) {
				batlog_save();
				base->batlog_mode = taglist->data > BATLOG_LAST ? 0 : taglist->data;
				base->batlog_cycle = batlog_setup();		
			} else
				taglist->data = base->batlog_mode;
			break;
		case TAG_BATCYCLE:
			if (cfgure)	tagerror(taglist, E_NOWRITE);
			else		taglist->data = base->batlog_cycle;
			break;
		case TAG_REQUESTSLEEP:    /* private tag */
			if (cfgure)	base->flags.goto_sleep = 1;   /* trigger delayed sleep */
			break;
		case TAG_SLEEPSUPPORTED:
			if (cfgure)	tagerror (taglist, E_NOWRITE);
			else		taglist->data = base->flags.sleepsupported;
			break;
		case TAG_TIMEREMAINING:
			if (cfgure)	tagerror (taglist, E_NOWRITE);
			else		taglist->data = base->timeleft;
			break;
		case TAG_POWERSOURCE:
			if (cfgure)	tagerror (taglist, E_NOWRITE);
			else		taglist->data = base->flags.ac_power;
			break;
		case TAG_BATTERYPRESENT:
			if (cfgure)	tagerror (taglist, E_NOWRITE);
			else 		taglist->data = base->flags.batpresent ? base->flags.bat_present : 0;
			break;
		}
		taglist++;
	}
	return rc;
}

void
apm_event_handler (int fd)
{
	apm_event_t event;
	int n;
	
	if ((n = read(fd, event, sizeof(apm_event_t))) > 0) {

		switch (event) {
		case APM_CRITICAL_SUSPEND:
			/* Do it fast */
			last_marked_time = time(0);
			last_marked_content = apmi->battery_percentage;
			ioctl(apmd_fd, APM_IOC_SUSPEND, NULL);
			break;
		case APM_SYS_SUSPEND:
		case APM_USER_SUSPEND:
			switch (event)
			{
			case APM_SYS_SUSPEND: apmd_log_event(event, "System Suspend"); break;
			case APM_USER_SUSPEND: apmd_log_event(event, "User Suspend"); break;
			}
			do_suspend = 1;
			if (call_proxy(event)) {
				APMD_SYSLOG(LOG_NOTICE, "Suspend rejected by proxy");
				if (apm_reject(apmd_fd) == -EINVAL) {
					APMD_SYSLOG(LOG_INFO, "Rejection is not supported by the apm subsystem. Proceeding with suspend.");
				} else {
					/* Rejection succeeded */
					do_suspend = 0;
				}
			}
			do_log_batstatus = 1;
			do_mark = 1;
			break;
		case APM_SYS_STANDBY:
		case APM_USER_STANDBY:
			switch (event)
			{
			case APM_SYS_STANDBY: apmd_log_event(event, "System Standby"); break;
			case APM_USER_STANDBY: apmd_log_event(event, "User Standby"); break;
			}
				do_standby = 1;
			if (call_proxy(event)) {
				APMD_SYSLOG(LOG_NOTICE, "Standby rejected by proxy");
				if (apm_reject(apmd_fd) == -EINVAL) {
					APMD_SYSLOG(LOG_INFO, "Rejection is not supported by the apm subsystem. Proceeding with standby.");
				} else {
					/* Rejection succeeded */
					do_standby = 0;
			}
			}
			do_log_batstatus = 1;
			do_mark = 1;
			break;
		case APM_CRITICAL_RESUME:
		case APM_NORMAL_RESUME:
		case APM_STANDBY_RESUME:
			switch(event)
			{
			case APM_CRITICAL_RESUME: apmd_log_event(event, "Critical Resume"); break;
			case APM_NORMAL_RESUME: apmd_log_event(event, "Normal Resume"); break;
			case APM_STANDBY_RESUME: apmd_log_event(event, "Standby Resume"); break;
			}
			call_proxy(event);
			do_log_batstatus = 1;
			do_mark = 1;
			suppress_bios_batlow = 0;
			suppress_apmd_batlow = 0;
			break;
		case APM_UPDATE_TIME:
			apmd_log_event(event, "Update Time");
			call_proxy(event);
			do_mark = 1;
			break;
		case APM_POWER_STATUS_CHANGE:
		/*
		 * With some APM BIOSes, power status changes can happen a LOT,
		 * e.g., for each change of estimated battery life (minutes,
		 * seconds, percent) when charging or discharging, battery full,
		 * empty, add/remove battery, etc.  Invoking the proxy on every
		 * such event could be wasteful.  Therefore, we just check
		 * (below) for power source changes.
		 */
		/* apmd_log_event(event, "Power Status Change"); */
			sleep(1); /* Wait for info to be updated after the change */
			if(apm_read(apmi))
				return;
			break;
		case APM_LOW_BATTERY:
			if (!ignore_bios_batlow && !suppress_bios_batlow && !suppress_apmd_batlow) {
				if (!quiet_bios_batlow)
					do_notify_batlow = 1;
				do_proxy_batlow = 1;
			}
			suppress_bios_batlow = 1;
			break;
#ifdef APM_CAPABILITY_CHANGE
		case APM_CAPABILITY_CHANGE:
			apmd_log_event(event, "Capability Change");
			call_proxy(event);
			break;
#endif
		case APMD_PSEUDO_EVENT:
#if doing_something_on_pseudo_events
			apmd_log_event(event, "Performing APM status check");
			call_proxy(event);
#endif
			break;
		default:
		/* These aren't errors; see the APM BIOS 1.2 spec.
		 * 0x000d-0x00ff	reserved system events
		 * 0x0100-0x01ff	reserved device events
		 * 0x0200-0x02ff	OEM-defined
		 * 0x0300-0xffff	reserved
		 */
			APMD_SYSLOG(LOG_ERR, "Received unknown event 0x%04x!!", event);
			break;
		} /* switch */

	/*
	 * Check for power source or charging changes.
	 *
	 * The main use for this is to give the proxy program the
	 * opportunity to reduce power consumption when running
	 * on batteries or charging them.
	 */
	if (
		apmi->ac_line_status != last_ac_line_status
		|| IS_CHARGING(*apmi) != last_battery_charging
	) {
		sprintf(
			msg,
			"Using %s power%s%s%s", 
			ac_line_status_descr(apmi->ac_line_status),
			ISNT_ON_LINE(*apmi) ?  "" : "; ",
			ISNT_ON_LINE(*apmi) ?  "" : battery_status_descr(apmi),
			ISNT_ON_LINE(*apmi) ?  "" : " battery"
		);
		apmd_log_event(APM_POWER_STATUS_CHANGE, msg);
		call_proxy(APM_POWER_STATUS_CHANGE);
		do_log_batstatus = 1;
		do_mark = 1;
		suppress_bios_batlow = 0;
		suppress_apmd_batlow = 0;
		last_ac_line_status = apmi->ac_line_status;
		last_battery_charging = IS_CHARGING(*apmi);
	}

	/*
	 * Check for battery insertion or removal
	 */
	if (
		IS_ABSENT(*apmi) != last_battery_absent
	) {
		do_log_batstatus = 1;
		last_battery_absent = IS_ABSENT(*apmi);
	}

	/*
	 * Some BIOSes fail to generate LOW BATTERY events,
	 * so we generate our own.
	 */
	if (!ignore_bios_batlow) {
		if (
			IS_LOW(*apmi)
			&& !IS_CHARGING(*apmi)
			&& ISNT_ON_LINE(*apmi)
		) {
			if (!suppress_bios_batlow && !suppress_apmd_batlow) {
				if (!quiet_bios_batlow)
					do_notify_batlow = 1;
				do_proxy_batlow = 1;
			}
			suppress_bios_batlow = 1;
		} else {
			suppress_bios_batlow = 0;
		}
	}

	if (
		warn_level >= 0
		&& apmi->battery_percentage >= 0
		&& apmi->battery_percentage <= 100
	) {
		if (
			apmi->battery_percentage <= warn_level
			&& !IS_CHARGING(*apmi)
			&& ISNT_ON_LINE(*apmi)
		) {
			if (!suppress_bios_batlow && !suppress_apmd_batlow) {
				do_notify_batlow = 1;
				do_proxy_batlow = 1;
			}
			suppress_apmd_batlow = 1;
		} else {
			suppress_apmd_batlow = 0;
		}
	}

	if ( do_notify_batlow ) {
		FILE *str;
		syslog(LOG_ALERT, "Warning: %s", "BATTERY IS LOW");
		/* Details will be given below if available */
		if (wall) {
			str = popen("wall", "w");
			fprintf(str, "Warning: %s\n", "BATTERY IS LOW");
			pclose(str);
		}
	}

	if ( do_proxy_batlow ) {
		call_proxy(APM_LOW_BATTERY);
	}

	/*
	 * If battery is now full or empty, reset charge rate calcs
	 */
	if (
		(apmi->battery_percentage == 0 && last_marked_content != 0)
		|| (apmi->battery_percentage == 100 && last_marked_content != 100)
	)
		do_mark = 1;

	do_warn_batlow = do_notify_batlow;

	if (
		(apmi->battery_percentage >= 0 && apmi->battery_percentage <= 100)
		&& apmi->battery_percentage != last_logged_content
		&& apmi->battery_percentage <= warn_level
		&& !IS_CHARGING(*apmi)
		&& ISNT_ON_LINE(*apmi)
	)
		do_warn_batlow = 1;

	if (
		(apmi->battery_percentage >= 0 && apmi->battery_percentage <= 100)
		&& apmi->battery_percentage != last_logged_content
		&& (
			apmi->battery_percentage == 0
			|| apmi->battery_percentage == 100
		)
	)
		do_log_batstatus = 1;

	if (
		(apmi->battery_percentage >= 0 && apmi->battery_percentage <= 100)
		&& apmi->battery_percentage != last_logged_content
		&& abs(apmi->battery_percentage - last_logged_content) >= percent_change
	)
		do_log_batstatus = 1;

	if ( IS_ABSENT(*apmi) ) {
		/* Battery absent */
		len = sprintf(
			msg,
			"Battery: %s",
			battery_status_descr(apmi)
		);
	} else if (apmi->battery_percentage < 0 || apmi->battery_percentage > 100) {
		/* Battery content value invalid */
		len = sprintf(
			msg,
			"Battery: ?%%, %s",
			battery_status_descr(apmi)
		);
	} else {
		/* Current battery content percentage value OK */
		int dt = time(0) - last_marked_time;
		int dp = apmi->battery_percentage - last_marked_content;
		int do_estimate_rate =
			last_marked_time > 0
			&& dt > 0
			&& last_marked_content >= 0
			&& last_marked_content <= 100;

		len = sprintf(
			msg,
			"Battery: %d%%, %s",
			apmi->battery_percentage,
			battery_status_descr(apmi)
		);

		if (
			event == APM_CRITICAL_RESUME
			|| event == APM_NORMAL_RESUME
			|| event == APM_STANDBY_RESUME
		) {
			/* We are resuming */
			if ( do_estimate_rate ) {
				if (
					dt > (60 * 60 * RESUME_HOURS)
					&& !IS_CHARGING(*apmi)
					&& dp < 0
				) {
					/*
					 * Suspend lasted a long time, so print the
					 * discharge rate in percentage points per day
					 */
					len += sprintf(
						msg + len,
						" (%+.2f%%/day over %s)",
						60 * 60 * 24 * (double)dp / (double)dt,
						apm_time(dt)
					);
				} else {
					/*
					 * Suspend didn't last a long time, so just print
					 * the change in content
					 */
					len += sprintf(
						msg + len,
						" (%+d%% over %s)",
						dp,
						apm_time(dt)
					);
				}
			}
		} else {
			/* We are not resuming */
			double ppm = dt ? (60. * (double)dp / (double)dt) : -1;

			if (
				do_estimate_rate
				&& dt >= MINIMUM_RATE_CALC_TIME
				&& (
					(dp > 0 && IS_CHARGING(*apmi))
					|| (dp < 0 && !IS_CHARGING(*apmi))
				)
				&& ppm <= 10.   /* Battery charging faster than 10%/min? Bogus! */
			) {
				len += sprintf(
					msg + len,
					" (%+.2f%%/min over %s)",
					ppm,
					apm_time(dt)
				);
			}
	
			len += sprintf(
				msg + len,
				", %s",
				apm_time(apmd_time(apmi))
			);

			if (
				do_estimate_rate
				&& dt >= MINIMUM_RATE_CALC_TIME
				&& dp > 0
				&& IS_CHARGING(*apmi)
			) {
				len += sprintf(
					msg + len,
					" to empty (%s to full)",
					apm_time((int)( (100 - apmi->battery_percentage) * (double)dt/dp ))
				);
			} else if (
				do_estimate_rate
				&& dt >= MINIMUM_RATE_CALC_TIME
				&& dp < 0
				&& !IS_CHARGING(*apmi)
			) {
				len += sprintf(
					msg + len,
					" (%s) to empty",
					apm_time((int)( apmi->battery_percentage * (double)dt/-dp ))
				);
			} else {
				/* Rate is not valid */
				len += sprintf(
					msg + len,
					" to empty"
				);
			}
		}
	}

	if (do_warn_batlow) {
		syslog(LOG_ALERT, "Warning: %s", msg);
		last_logged_content = apmi->battery_percentage;
	} else if (do_log_batstatus) {
		APMD_SYSLOG(LOG_INFO, "%s", msg);
		last_logged_content = apmi->battery_percentage;
	}

	if (do_mark) {
		last_marked_time = time(0);
		last_marked_content = apmi->battery_percentage;
	}

	if (do_suspend)
		apmd_suspend();

	if (do_standby)
		apmd_standby();

	return;
}

	}
}

void
apm_timer (struct tagitem *taglist)
{
	struct moddata_pmac *base = &modbase_pmac;
	struct tagitem args[6];
	int val, cf;

	taglist_init (args);

	val = base->timeleft;
	cf = pmac_update_flags ();      /* ac power and cover status */
	pmac_update_batteryinfo (cf);

	if (cf & PMU_ENV_AC_POWER) {
		taglist_add (args, TAG_POWERCHANGED, base->flags.ac_power);
		if (!base->flags.ac_power)      /* running on Battery */
			base->batlog_cycle++;   /* then increase cycle */
	}
	if (val != base->timeleft && !base->flags.ac_power) {
		taglist_add (args, TAG_TIMECHANGED, base->timeleft);
		batlog_write(base->timeleft);
	}

	if (args[0].tag != TAG_END)
		process_queue (CONFIGQUEUE, args);  /* distribute changes to other modules */
}


/* -------------------------------  MISCELLANEOUS FUNCTIONS ----------------------------------- */

/* This function put the machine into sleep mode. It tries pmud first. If it was not
   available, it would go directly over the PMU.
   Very importent is, that no modifier key is pressed, when this function is called,
   because this would confuse the input driver after wakeup. This case is not
   fully avoided, because this function is not atomic and with some fast actions
   the user could bypass our security gate. */

void
activate_sleepmode (int mode)
{
	struct moddata_apm *base = &modbase_apm;

	sync();
	if (mode == MODE_SUSPEND)
		ioctl(base->fd_apm, APM_IOC_SUSPEND, NULL);
	else
		ioctl(base->fd_apm, APM_IOC_STANDBY, NULL);
		
}

/* This function gets the battery status from the PMU kernel driver via
 * /proc/pmu and fill all battery slots of moddata struct, also if less
 * batteries are present.The following flags were set accordingly:
 * ac_power, bat_present and charging.
 */
void
apm_update_batteryinfo (int cf)
{
	struct moddata_apm *base = &modbase_apm;
	FILE *fd;
	char buffer[100], apm_driver[10], apm_units[10];
	int apm_ver_major, apm_ver_minor, apm_flags, apm_ac_status, apm_bat_status;
	int apm_bat_flags, apm_bat_percent, apm_bat_time;

	if ((fd = fopen ("/proc/apm","r"))) {
		fgets (buffer, sizeof (buffer), fd);
		buffer[sizeof(buffer) - 1] = 0;
		fclose(fd);

		if (buffer[0] != 'B') {
			sscanf(buffer, "%s %d.%d %x %x %x %x %d%% %d %s\n",
			   apm_driver, &apm_ver_major, &apm_ver_minor, &apm_flags,
			   &apm_ac_status, &apm_bat_status, &apm_bat_flags,
			   &apm_bat_percent, &apm_bat_time, apm_units);		
			apm_bat_time /= strncmp(apm_units, "min", 3) ? 1 : 60;
			if (apm_bat_percent > 100) apm_bat_pecent = -1;
		} else { /* old style not supported. kernel version < 1.3 */
			strcpy (driver, "pre-0.7");
			apm_ver_major = apm_ver_minor = apm_flags = 0;
			apm_ac_status = apm_bat_status = apm_bat_flags = 0xff;
			apm_bat_percent = apm_bat_time = -1;		
		}

		base->charge = apm_bat_percent;
		base->timeleft = apm_bat_time;
		base->flags.ac_power = (apm_ac_status == AC_LINE_STATUS_ON) ? 1 : 0;
		base->flags.bat_present = ((apm_bat_status == BATTERY_STATUS_ABSENT)
		                  || (apm_bat_flags & BATTERY_FLAGS_ABSENT)) ? 0 : 1;
}

/* --------------------- BATTERY LOGFILE DEBUG FUNCTIONS --------------------- */
int
batlog_setup()
{
	struct moddata_apm *base = &modbase_apm;
	FILE *fd;
	char buffer[100], *token;
	char batlog[STDBUFFERLEN];
	int chargeold = 0, chargenew, cycle = -1;

	if (base->batlog_mode) {
		cycle = 1;
		if ((fd = fopen (DEFAULT_BATCYCLE,"r"))) {
			while (fgets (buffer, sizeof (buffer), fd))
				if ((token = strtok (buffer,":\n"))) {
					if (!strncmp ("cycle", token, 5))
						cycle = atoi (strtok(0,":\n"));
					else if (!strncmp ("charge", token, 6))
						chargeold = atoi(strtok(0, ":\n"));
					else
						strtok (0,":\n");
				}
			fclose(fd);
			if (!base->flags.ac_power) {
				chargenew = base->charge;
				if ((chargenew-chargeold) > 4)
					cycle++;  /* start new cycle */
			}
		}
		snprintf (batlog, STDBUFFERLEN, DEFAULT_BATLOG, cycle);
		print_error(_("INFO: Current battery cycle: %d, active logfile: %s.\n"),
			cycle, base->batlog_mode == BATLOG_LOG ? batlog : "none");
	}
	return cycle;
}

void
batlog_save()
{
	struct moddata_apm *base = &modbase_apm;
	FILE *fd;

	if (base->batlog_mode)
		if ((fd = fopen (DEFAULT_BATCYCLE,"w"))) {
			fprintf (fd,"cycle   : %d\n", base->batlog_cycle);
			fprintf (fd,"charge  : %d\n", base->charge);
			fclose(fd);
		}
}

void
batlog_write(long timerem)
{
	struct moddata_apm *base = &modbase_apm;
	struct timeval tv;
	char batlog[STDBUFFERLEN];
	FILE *fd;
	static long curtime = 0;
	int rc;

	if (base->batlog_mode != BATLOG_LOG)
		return;
		
	snprintf (batlog, STDBUFFERLEN, DEFAULT_BATLOG, base->batlog_cycle);
	rc = check_devorfile(batlog, TYPE_FILE);
	if (rc == E_NOEXIST) {
		if ((fd = fopen(batlog, "w")) != NULL) { /* open new protocol file */
			fprintf(fd, "# battery cycle %d\n# time\tcharge\ttimerem.\n", base->batlog_cycle);
			fclose(fd);
			rc = 0;
		} else
			rc = E_OPEN;
	}
		
	/* to evaluate battery degradation current battery values
	   are written to a lofile for further investigation.
	   Each battery charge/discharge cycle in a seperate file. */
	if (rc == 0 && timerem > -1) {
		gettimeofday(&tv, NULL);
 		if (tv.tv_sec != curtime) {
			curtime = tv.tv_sec;
			if ((fd = fopen(batlog, "a")) != NULL) {    /* open protocol file */
				fprintf(fd, "%ld\t%d\t%ld\n", tv.tv_sec, base->charge, timerem);
   				fclose(fd);
			}
		}
	}
}
#endif /* WITH_MODULE_APM */
