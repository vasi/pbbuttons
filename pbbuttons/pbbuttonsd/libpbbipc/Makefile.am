## Process this file with automake to produce Makefile.in


lib_LIBRARIES = libpbbuttons.a

include_HEADERS = pbb.h pbbipc.h pbbtaglist.h pbbtags.h pbberrno.h

libpbbuttons_a_SOURCES = pbb_ipc.c pbb_misc.c pbb_taglist.c

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif
