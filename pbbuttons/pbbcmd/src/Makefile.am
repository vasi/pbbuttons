## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl -I$(top_srcdir)/../pbbuttonsd/libpbbipc

bin_PROGRAMS = pbbcmd

pbbcmd_SOURCES = pbbcmd.c pbbcmd.h gettext_macros.h

pbbcmd_LDADD = -lpbb $(INTLLIBS)
pbbcmd_LDFLAGS = -L$(top_srcdir)/../pbbuttonsd/libpbbipc
##pbbcmd_DEPENDENCIES = $(top_srcdir)/../pbbuttonsd/libpbbipc/libpbb.a

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif


