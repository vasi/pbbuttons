## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl @GTK_CFLAGS@ -I$(top_srcdir)/../pbbuttonsd/libpbbipc

bin_PROGRAMS = powerprefs

powerprefs_SOURCES = \
	powerprefs.c \
	init.c init.h \
	msghandler.c msghandler.h \
	callbacks.c callbacks.h \
	interface.c interface.h \
	support.c support.h

powerprefs_LDADD = @GTK_LIBS@ $(INTLLIBS) -lpbb
powerprefsLDFLAGS = -L$(top_srcdir)/../pbbuttonsd/libpbbipc
##powerprefs_DEPENDENCIES = $(top_srcdir)/../pbbuttonsd/libpbbipc/libpbb.a

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif

