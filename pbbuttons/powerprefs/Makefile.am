## Process this file with automake to produce Makefile.in

SUBDIRS = . src intl po

EXTRA_DIST = autogen.sh powerprefs.glade powerprefs.gladep TODO BUGS powerprefs.1

man_MANS = powerprefs.1

noinst_PROGRAMS = ccdv
ccdv_SOURCES = ccdv.c

ccdv:	ccdv.c
		@${HOSTCC} -O1 -o ccdv ccdv.c
.SILENT: ccdv

install-data-local:
	@$(NORMAL_INSTALL)
	if test -d $(srcdir)/pixmaps; then \
	  $(mkinstalldirs) $(DESTDIR)$(pkgdatadir)/pixmaps; \
	  for pixmap in $(srcdir)/pixmaps/*; do \
	    if test -f $$pixmap; then \
	      $(INSTALL_DATA) $$pixmap $(DESTDIR)$(pkgdatadir)/pixmaps; \
	    fi \
	  done \
	fi

dist-hook:
	if test -d pixmaps; then \
	  mkdir $(distdir)/pixmaps; \
	  for pixmap in pixmaps/*; do \
	    if test -f $$pixmap; then \
	      cp -p $$pixmap $(distdir)/pixmaps; \
	    fi \
	  done \
	fi

