## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl @GTK_CFLAGS@ -I$(top_srcdir)/../pbbuttonsd/libpbbipc

bin_PROGRAMS = gtkpbbuttons

gtkpbbuttons_SOURCES = \
	gtkpbbuttons.c \
	gtkpbinit.c gtkpbinit.h \
	gtkinterface.c gtkinterface.h \
	support.c support.h \
	audio.c audio.h

gtkpbbuttons_LDADD = @GTK_LIBS@ $(INTLLIBS) @PTHREAD_LIB@ @AUDIOFILE_LIBS@ -lpbb
gtkpbbuttons_LDFLAGS = -L$(top_srcdir)/../pbbuttonsd/libpbbipc
##gtkpbbuttons_DEPENDENCIES = $(top_srcdir)/../pbbuttonsd/libpbbipc/libpbb.a

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif

