## Process this file with automake to produce Makefile.in

INCLUDES = \
	-DPACKAGE_DAA_DIR=\""$(datadir)"\" \
	-DPACKAGE_DATA_DIR=\"/home/grimm/Entwicklung/Projekte/pbbuttons/gtkpbbuttons\" \
	-DPACKAGE_LOCALE_DIR=\""$(prefix)/$(DATADIRNAME)/locale"\" \
	@PACKAGE_CFLAGS@ @PBB_CFLAGS@

bin_PROGRAMS = gtkpbbuttons

gtkpbbuttons_SOURCES = \
	gtkpbbuttons.c \
	gtkpbinit.c gtkpbinit.h \
	gtkinterface.c gtkinterface.h \
	support.c support.h \
	audio.c audio.h \
	themes.c themes.h layout_classic.c layout_macosx.c \
	gettext_macros.h

gtkpbbuttons_LDADD = @PACKAGE_LIBS@ @PBB_LDADD@ $(INTLLIBS) @PTHREAD_LIB@ @AUDIOFILE_LIBS@
gtkpbbuttons_LDFLAGS = @PBB_LDFLAGS@

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif


