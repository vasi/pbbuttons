## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl @GTK_CFLAGS@

bin_PROGRAMS = gtkpbbuttons

gtkpbbuttons_SOURCES = \
	gtkpbbuttons.c \
	gtkpbinit.c gtkpbinit.h \
	gtkinterface.c gtkinterface.h \
	support.c support.h \
	errorcodes.h \
	audio.c audio.h \
	module_cipc.c module_cipc.h pbbipc.h\
	taglist.c taglist.h \
	tags.h

gtkpbbuttons_LDADD = @GTK_LIBS@ $(INTLLIBS) @PTHREAD_LIB@ @AUDIOFILE_LIBS@

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif


