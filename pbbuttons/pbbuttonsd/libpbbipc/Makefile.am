## Process this file with automake to produce Makefile.in


lib_LIBRARIES = libpbb.a

include_HEADERS = pbb.h pbbmisc.h pbbipc.h pbbtaglist.h pbbtags.h pbberrno.h

libpbb_a_SOURCES = pbb_lib.c pbb_ipc.c pbb_errno.c pbb_misc.c pbb_taglist.c

if DEBUG
AM_CFLAGS1 = -g -DDEBUG
else
AM_CFLAGS1 = -O2
endif
if BATLOG
AM_CFLAGS2 = -DBATLOG
endif
AM_CFLAGS = $(AM_CFLAGS1) $(AM_CFLAGS2)
