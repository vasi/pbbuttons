## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl @PBB_CFLAGS@

bin_PROGRAMS = pbbcmd

pbbcmd_SOURCES = pbbcmd.c pbbcmd.h gettext_macros.h

pbbcmd_LDADD = -lpbb $(INTLLIBS)
pbbcmd_LDFLAGS = @PBB_LDFLAGS@

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif


