## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl -I$(top_srcdir)/libpbbipc @PACKAGE_CFLAGS@ 

bin_PROGRAMS = pbbuttonsd

pbbuttonsd_SOURCES = \
	pbbuttonsd.c \
	init.c init.h systems.h \
	input_manager.c input_manager.h \
	support.c support.h \
	class_config.c class_config.h \
	module_system.c module_system.h \
	module_powersave.c module_powersave.h \
	module_display.c module_display.h \
	module_cdrom.c module_cdrom.h \
	class_backlight.c class_backlight.h \
	driver_backlight_sysfs.c driver_backlight_sysfs.h \
	class_mixer.c class_mixer.h \
	gettext_macros.h pbbinput.h

EXTRA_pbbuttonsd_SOURCES = ibam_stub.cpp ibam_stub.h ibam.hpp ibam.inl \
						   module_pmac.c module_pmac.h \
						   module_acpi.c module_acpi.h \
						   module_imac.c module_imac.h \
						   driver_backlight_pmu.c driver_backlight_pmu.h \
						   driver_backlight_x1600.c driver_backlight_x1600.h \
						   driver_backlight_gma950.c driver_backlight_gma950.h \
						   driver_mixer_oss.c driver_mixer_oss.h \
						   driver_mixer_alsa.c driver_mixer_alsa.h \
						   module_peep.c module_peep.h debug.h \
						   tcp.c tcp.h

pbbuttonsd_LDADD = -lpbb $(INTLLIBS) $(PB_OBJECTS) $(PB_LIBS) @PACKAGE_LIBS@
pbbuttonsd_LDFLAGS = -L$(top_srcdir)/libpbbipc
pbbuttonsd_DEPENDENCIES = $(PB_OBJECTS)

if DEBUG
AM_CFLAGS1 = -DDEBUG
AM_CXXFLAGS = -DDEBUG
endif

AM_CFLAGS = $(AM_CFLAGS1) $(ALSA_CFLAGS)
