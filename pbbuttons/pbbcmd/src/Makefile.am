## Process this file with automake to produce Makefile.in

INCLUDES = -I$(top_srcdir)/intl

bin_PROGRAMS = pbbcmd

pbbcmd_SOURCES = \
	pbbcmd.c pbbcmd.h\
	tags.h taglist.c taglist.h \
	module_cipc.c module_cipc.h pbbipc.h\
	gettext_macros.h errorcodes.h \
	pbbipc.h

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif
