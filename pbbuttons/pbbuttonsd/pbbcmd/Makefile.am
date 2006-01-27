## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl -I$(top_srcdir)/libpbbipc @PACKAGE_CFLAGS@

bin_PROGRAMS = pbbcmd

pbbcmd_SOURCES = pbbcmd.c pbbcmd.h gettext_macros.h

pbbcmd_LDADD = -lpbb $(INTLLIBS) @PACKAGE_LIBS@
pbbcmd_LDFLAGS = -L$(top_srcdir)/libpbbipc

if DEBUG
AM_CFLAGS = -DDEBUG
endif
