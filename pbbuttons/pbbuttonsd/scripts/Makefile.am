## Process this file with automake to produce Makefile.in

EXTRA_DIST = PMac_G3 PMac_3400 PMac_Core99 pwrctl-wrapper

install-data-local:
	@$(NORMAL_INSTALL)
	@if !(test -d $(sysconfdir)/power); then \
		mkdir -p $(sysconfdir)/power; \
	fi;
	$(INSTALL) -d $(sysconfdir)
	$(INSTALL_SCRIPT) $(srcdir)/PMac_G3 $(sysconfdir)/power/
	$(INSTALL_SCRIPT) $(srcdir)/PMac_3400 $(sysconfdir)/power/
	$(INSTALL_SCRIPT) $(srcdir)/PMac_Core99 $(sysconfdir)/power/
	@if (test -d $(sysconfdir)/apm); then \
		$(INSTALL_SCRIPT) $(srcdir)/pwrctl-wrapper $(sysconfdir)/apm/; \
	fi;
	
