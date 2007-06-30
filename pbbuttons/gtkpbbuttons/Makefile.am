## Process this file with automake to produce Makefile.in

SUBDIRS = . src intl po

EXTRA_DIST = autogen.sh BUGS gtkpbbuttons.1 gtkpbbuttons.themes.5

man_MANS = gtkpbbuttons.1 gtkpbbuttons.themes.5

noinst_PROGRAMS = ccdv
ccdv_SOURCES = ccdv.c

ccdv:	ccdv.c
		@${HOSTCC} -O1 -o ccdv ccdv.c
.SILENT: ccdv

install-data-local:
	@$(NORMAL_INSTALL)
	set -e; if test -d $(srcdir)/themes; then \
	  $(mkinstalldirs) $(DESTDIR)$(pkgdatadir)/themes; \
	  for themedir in $(srcdir)/themes/*; do \
	    theme=themes/`basename $$themedir`; \
	    if test -d $$themedir; then \
	      $(mkinstalldirs) $(DESTDIR)$(pkgdatadir)/$$theme; \
	        for file in $$themedir/*; do \
	        if test -f $$file; then \
	          $(INSTALL_DATA) $$file $(DESTDIR)$(pkgdatadir)/$$theme; \
	        fi; \
	      done; \
	    fi; \
	  done; \
	fi;

dist-hook:
	if test -d themes; then \
	  mkdir $(distdir)/themes; \
	  for theme in themes/*; do \
	    if test -d $$theme; then \
	      if test "$$theme" != "themes/CVS"; then \
	        mkdir $(distdir)/$$theme; \
	        for file in $$theme/*; do \
	          if test -f $$file; then \
	    	    cp -p $$file $(distdir)/$$theme; \
		  fi; \
	        done; \
	      fi; \
	    fi; \
	  done; \
	fi;


