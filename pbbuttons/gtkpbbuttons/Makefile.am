## Process this file with automake to produce Makefile.in

SUBDIRS = po src debian

EXTRA_DIST = autogen.sh BUGS gtkpbbuttons.1

man_MANS = gtkpbbuttons.1

install-data-local:
	@$(NORMAL_INSTALL)
	if test -d $(srcdir)/themes; then \
	  $(mkinstalldirs) $(DESTDIR)$(datadir)/themes; \
	  for pixmap in $(srcdir)/themes/*; do \
	    if test -f $$pixmap; then \
	      $(INSTALL_DATA) $$pixmap $(DESTDIR)$(datadir)/themes; \
	    fi; \
	  done; \
	fi;

dist-hook:
	if test -d themes; then \
	  mkdir $(distdir)/themes; \
	  for pixmap in themes/*; do \
	    if test -f $$pixmap; then \
	      cp -p $$pixmap $(distdir)/themes; \
	    fi; \
	  done; \
	fi;

