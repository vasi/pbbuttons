## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl -I$(top_srcdir)/libpbbipc @PACKAGE_CFLAGS@ 

bin_PROGRAMS = pbbuttonsd

pbbuttonsd_SOURCES = \
	pbbuttonsd.c \
	init.c init.h systems.h \
	input_manager.c input_manager.h \
	support.c support.h \
	config_manager.c config_manager.h \
	module_pmac.c module_pmac.h \
	module_system.c module_system.h \
	module_powersave.c module_powersave.h \
	module_display.c module_display.h \
	module_cdrom.c module_cdrom.h \
	module_mixer.c module_mixer.h \
	module_ossmixer.c module_ossmixer.h \
	module_alsamixer.c module_alsamixer.h \
	class_backlight.c class_backlight.h \
	driver_backlight_sysfs.c driver_backlight_sysfs.h \
	driver_backlight_pmu.c driver_backlight_pmu.h \
	gettext_macros.h pbbinput.h

EXTRA_pbbuttonsd_SOURCES = ibam_stub.cpp ibam_stub.h ibam.hpp ibam.inl \
						   module_peep.c module_peep.h debug.h \
						   tcp.c tcp.h

pbbuttonsd_LDADD = -lpbb $(INTLLIBS) $(ALSA_LIBS) $(PB_OBJECTS) $(PB_LIBS) @PACKAGE_LIBS@
pbbuttonsd_LDFLAGS = -L$(top_srcdir)/libpbbipc
pbbuttonsd_DEPENDENCIES = $(PB_OBJECTS)

if DEBUG
AM_CFLAGS1 = -DDEBUG
AM_CXXFLAGS = -DDEBUG
endif

AM_CFLAGS = $(AM_CFLAGS1) $(ALSA_CFLAGS)

