## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl
## -I$(top_srcdir)/libpbbipc

bin_PROGRAMS = pbbuttonsd

pbbuttonsd_SOURCES = \
	pbbuttonsd.c \
	init.c init.h \
	input_manager.c input_manager.h \
	support.c support.h errorcodes.h \
	tags.h taglist.c taglist.h \
	module_sipc.c module_sipc.h \
	module_pmac.c module_pmac.h \
	module_powersave.c module_powersave.h \
	module_display.c module_display.h \
	module_cdrom.c module_cdrom.h \
	module_ossmixer.c module_ossmixer.h \
	module_peep.c module_peep.h \
	configfile.c configfile.h \
	tcp.c tcp.h gettext_macros.h \
	pbbipc.h

##pbbuttonsd_LDADD = -ldl -lpbbipc $(INTLLIBS)
##pbbuttonsd_LDFLAGS = -L$(top_srcdir)/libpbbipc
##pbbuttonsd_DEPENDENCIES = $(top_srcdir)/libpbbipc/libpbbipc.a

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif
