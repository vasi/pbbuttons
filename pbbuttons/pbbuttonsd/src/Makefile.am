## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl -I$(top_srcdir)/libpbbipc

bin_PROGRAMS = pbbuttonsd

pbbuttonsd_SOURCES = \
	pbbuttonsd.c \
	init.c init.h systems.h \
	input_manager.c input_manager.h \
	support.c support.h \
	module_pmac.c module_pmac.h \
	module_system.c module_system.h \
	module_powersave.c module_powersave.h \
	module_display.c module_display.h \
	module_cdrom.c module_cdrom.h \
	module_ossmixer.c module_ossmixer.h \
	module_peep.c module_peep.h \
	configfile.c configfile.h \
	tcp.c tcp.h gettext_macros.h pbbinput.h \
	i2c-dev.h debug.h

pbbuttonsd_LDADD = -ldl -lpbb $(INTLLIBS)
pbbuttonsd_LDFLAGS = -L$(top_srcdir)/libpbbipc
##pbbuttonsd_DEPENDENCIES = $(top_srcdir)/libpbbipc/libpbb.a

if DEBUG
AM_CFLAGS1 = -g -O -DDEBUG
else
AM_CFLAGS1 = -O2
endif

if BATLOG
AM_CFLAGS2 = -DBATLOG -DBATCYCLE
else
if BATCYCLE
AM_CFLAGS2 = -DBATCYCLE
endif
endif

AM_CFLAGS = $(AM_CFLAGS1) $(AM_CFLAGS2)
