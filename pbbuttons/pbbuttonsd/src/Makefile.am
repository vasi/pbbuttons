## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl -I$(top_srcdir)/libpbbipc

bin_PROGRAMS = pbbuttonsd

pbbuttonsd_SOURCES = \
	pbbuttonsd.c \
	mixer.c mixer.h \
	backlight.c backlight.h \
	event.c event.h \
	init.c init.h errorcodes.h \
	serveripc.c serveripc.h \
	adbpmu.c adbpmu.h \
	tcp.c tcp.h \
	configfile.c configfile.h

pbbuttonsd_LDADD = -ldl -lpbbipc $(INTLLIBS)
pbbuttonsd_LDFLAGS = -L$(top_srcdir)/libpbbipc
pbbuttonsd_DEPENDENCIES = $(top_srcdir)/libpbbipc/libpbbipc.a

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif
