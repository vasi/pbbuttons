## Process this file with automake to produce Makefile.in


lib_LIBRARIES = libpbbipc.a

include_HEADERS = pbbipc.h

libpbbipc_a_SOURCES = pbbipc.c

if DEBUG
AM_CFLAGS = -g -DDEBUG
else
AM_CFLAGS = -O2
endif
