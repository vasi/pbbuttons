## Process this file with automake to produce Makefile.in

SUBDIRS = . intl libpbbipc pbbcmd po src

EXTRA_DIST = autogen.sh BUGS pbbcmd.1 pbbuttonsd.1 pbbuttonsd.cnf.5\
			 pbbuttonsd.cnf.in config.rpath Doxyfile.in

man_MANS = pbbuttonsd.1 pbbuttonsd.cnf.5 pbbcmd.1

noinst_PROGRAMS = ccdv
ccdv_SOURCES = ccdv.c

ccdv:	ccdv.c
		@${HOSTCC} -O1 -o ccdv ccdv.c
.SILENT: ccdv

if DOXYGEN_DOCS_ENABLED
all-local: doxygen-docs
endif

doxygen-docs:
	${QUIET} $(DOXYGEN)

install-data-local:
	@$(NORMAL_INSTALL)
	$(INSTALL) -d $(DESTDIR)$(sysconfdir)
	$(INSTALL) -d $(DESTDIR)$(localstatedir)/pbbuttons
	$(INSTALL) -d $(DESTDIR)$(localstatedir)/ibam
	$(INSTALL_DATA) --suffix=.old -b $(srcdir)/pbbuttonsd.cnf $(DESTDIR)$(sysconfdir)/pbbuttonsd.cnf
	@for dir in power power/scripts.d power/event.d; do \
		$(INSTALL) -d $(DESTDIR)$(sysconfdir)/$$dir; \
		src=`basename $$dir`; \
		if [ $$src == $$dir ]; then src=""; fi; \
		for file in $(srcdir)/scripts/$$src/*; do \
			name=`basename $$file`; \
			if [ "$$src" != "" ] && [ "$$src" != "scripts.d" ]; then \
				$(LN_S) -f ../scripts.d/$$name $(DESTDIR)$(sysconfdir)/$$dir/$$name; \
			elif test -x $$file; then \
				$(INSTALL_SCRIPT) $$file $(DESTDIR)$(sysconfdir)/$$dir/; \
			elif test -f $$file; then \
				$(INSTALL_DATA) $$file $(DESTDIR)$(sysconfdir)/$$dir/; \
			fi; \
		done; \
	done;
	
dist-hook:
	@for dir in scripts scripts/scripts.d scripts/event.d; do \
		$(INSTALL) -d $(distdir)/$$dir; \
		for file in $(srcdir)/$$dir/*; do \
			if [ `basename $$file` == "laptop-mode" ]; then \
				continue; \
			elif test -x $$file; then \
				$(INSTALL_SCRIPT) $$file $(distdir)/$$dir/; \
			elif test -f $$file; then \
				$(INSTALL_DATA) $$file $(distdir)/$$dir/; \
			fi; \
		done; \
	done;
	$(INSTALL) -d $(distdir)/srcdoc;
	$(INSTALL) -d $(distdir)/doc/images;
	@for file in $(srcdir)/srcdoc/*; do \
		if [ `basename $$file` == "index.html" ]; then \
			$(INSTALL_DATA) $$file $(distdir)/doc/; \
		else \
			$(INSTALL_DATA) $$file $(distdir)/srcdoc/; \
		fi; \
	done;
	@for file in $(srcdir)/srcdoc/images/*; do \
		$(INSTALL_DATA) $$file $(distdir)/doc/images; \
	done;

