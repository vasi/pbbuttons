## Process this file with automake to produce Makefile.in

## INCLUDES = -I/lib/modules/`uname -r`/build/include

lib_LIBRARIES = libpbb.a

include_HEADERS = pbb.h pbbmisc.h pbbipc.h pbbtaglist.h pbbtags.h pbberrno.h pbblist.h

libpbb_a_SOURCES = pbb_lib.c pbb_ipc.c pbb_errno.c pbb_misc.c pbb_taglist.c pbb_list.c gettext_macros.h

if DEBUG
AM_CFLAGS1 = -g -DDEBUG
else
AM_CFLAGS1 = -O2
endif
AM_CFLAGS = $(AM_CFLAGS1)
