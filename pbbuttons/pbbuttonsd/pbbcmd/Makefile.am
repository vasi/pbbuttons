## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl -I$(top_srcdir)/libpbbipc

bin_PROGRAMS = pbbcmd

pbbcmd_SOURCES = pbbcmd.c pbbcmd.h gettext_macros.h

pbbcmd_LDADD = -lpbb $(INTLLIBS)
pbbcmd_LDFLAGS = -L$(top_srcdir)/libpbbipc

if DEBUG
AM_CFLAGS1 = -g -DDEBUG
else
AM_CFLAGS1 = -O2
endif
if BATLOG
AM_CFLAGS2 = -DBATLOG
endif
AM_CFLAGS = $(AM_CFLAGS1) $(AM_CFLAGS2)
