## Process this file with automake to produce Makefile.in

SUBDIRS = intl libpbbipc pbbcmd po src scripts

EXTRA_DIST = autogen.sh BUGS setupenv.sh pbbcmd.1 pbbuttonsd.1 pbbuttonsd.conf.5 pbbuttonsd.conf

man_MANS = pbbuttonsd.1 pbbuttonsd.conf.5 pbbcmd.1

install-data-local:
	@$(NORMAL_INSTALL)
	$(INSTALL) -d $(DESTDIR)$(sysconfdir)
	$(INSTALL) -d $(DESTDIR)$(localstatedir)/pbbuttons
	$(INSTALL_DATA) --suffix=.old -b $(srcdir)/pbbuttonsd.conf $(DESTDIR)$(sysconfdir)/pbbuttonsd.conf

