## Process this file with automake to produce Makefile.in

laptop = @laptop@

SUBDIRS = intl libpbbipc pbbcmd po src scripts debian

EXTRA_DIST = autogen.sh BUGS setupenv.sh pbbcmd.1 pbbuttonsd.1 pbbuttonsd.conf.5 pbbuttonsd.conf

man_MANS = pbbuttonsd.1 pbbuttonsd.conf.5 pbbcmd.1

install-data-local:
	@$(NORMAL_INSTALL)
	$(INSTALL) -d $(sysconfdir)
	$(INSTALL) -d $(localstatedir)/pbbuttons
	$(INSTALL_DATA) --suffix=.old -b $(srcdir)/pbbuttonsd.conf $(localstatedir)/pbbuttons/pbbuttonsd.conf
	@$(LN_S) $(localstatedir)/pbbuttons/pbbuttonsd.conf $(sysconfdir)/pbbuttonsd.conf

