## Process this file with automake to produce Makefile.in

SUBDIRS = intl po libpbbipc src debian

EXTRA_DIST = autogen.sh BUGS setupenv.sh pbbuttonsd.1 pbbuttonsd.conf.5 pbbuttonsd.conf

man_MANS = pbbuttonsd.1 pbbuttonsd.conf.5

install-data-local:
	@$(NORMAL_INSTALL)
	mv -f /etc/pbbuttonsd.conf /etc/pbbuttonsd.conf.old
	$(INSTALL_DATA) $(srcdir)/pbbuttonsd.conf /etc/pbbuttonsd.conf
