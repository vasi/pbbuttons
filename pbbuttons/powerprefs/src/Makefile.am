## Process this file with automake to produce Makefile.in

INCLUDES = \
	-DPACKAGE_DATA_DIR=\""$(datadir)"\" \
	-DPACKAGE_LOCALE_DIR=\""$(prefix)/$(DATADIRNAME)/locale"\" \
	@PACKAGE_CFLAGS@ @PBB_CFLAGS@

bin_PROGRAMS = powerprefs

powerprefs_SOURCES = \
	powerprefs.c \
	init.c init.h \
	msghandler.c msghandler.h \
	support.c support.h \
	interface.c interface.h \
	callbacks.c callbacks.h \
	taghandler.c taghandler.h \
	gettext_macros.h

powerprefs_LDADD = @PACKAGE_LIBS@ @PBB_LDADD@ $(INTLLIBS)
powerprefs_LDFLAGS = @PBB_LDFLAGS@

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif

