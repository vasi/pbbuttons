## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl @GTK_CFLAGS@ @PBBIPC_FLAGS@

bin_PROGRAMS = gtkpbbuttons

gtkpbbuttons_SOURCES = \
	gtkpbbuttons.c \
	gtkpbinit.c gtkpbinit.h \
	gtkinterface.c gtkinterface.h \
	support.c support.h \
	errorcodes.h \
	audio.c audio.h

gtkpbbuttons_LDADD = @GTK_LIBS@ $(INTLLIBS) -lpbbipc @PTHREAD_LIB@ @AUDIOFILE_LIBS@
gtkpbbuttons_LDFLAGS = @PBBIPC_LDFLAGS@

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif


