## Process this file with automake to produce Makefile.inF

EXTRA_DIST = PMac_G3 PMac_3400 PMac_Core99

install-data-local:
	@$(NORMAL_INSTALL)
	@if !(test -d $(sysconfdir)/power); then \
		mkdir -p $(sysconfdir)/power; \
	fi;
	$(INSTALL) -d $(sysconfdir)
	$(INSTALL_SCRIPT) $(srcdir)/PMac_G3 $(sysconfdir)/power/
	$(INSTALL_SCRIPT) $(srcdir)/PMac_3400 $(sysconfdir)/power/
	$(INSTALL_SCRIPT) $(srcdir)/PMac_Core99 $(sysconfdir)/power/
