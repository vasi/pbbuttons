## Process this file with automake to produce Makefile.in

SUBDIRS = intl libpbbipc po src scripts debian

EXTRA_DIST = autogen.sh BUGS setupenv.sh pbbuttonsd.1 pbbuttonsd.conf.5 pbbuttonsd.conf

man_MANS = pbbuttonsd.1 pbbuttonsd.conf.5

install-data-local:
	@$(NORMAL_INSTALL)
	@if test -f $(sysconfdir)/pbbuttonsd.conf; then \
		mv -f $(sysconfdir)/pbbuttonsd.conf $(sysconfdir)/pbbuttonsd.conf.old; \
	fi;
	$(INSTALL) -d $(sysconfdir)
	$(INSTALL_DATA) $(srcdir)/pbbuttonsd.conf $(sysconfdir)/pbbuttonsd.conf

