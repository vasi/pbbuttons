## Process this file with automake to produce Makefile.in

EXTRA_DIST = PMac_G3 PMac_3400 PMac_Core99 pwrctl-wrapper

install-data-local:
	@$(NORMAL_INSTALL)
	@if !(test -d $(DESTDIR)$(sysconfdir)/power); then \
		mkdir -p $(DESTDIR)$(sysconfdir)/power; \
	fi;
	$(INSTALL) -d $(DESTDIR)$(sysconfdir)
	$(INSTALL_SCRIPT) $(srcdir)/PMac_G3 $(DESTDIR)$(sysconfdir)/power/
	$(INSTALL_SCRIPT) $(srcdir)/PMac_3400 $(DESTDIR)$(sysconfdir)/power/
	$(INSTALL_SCRIPT) $(srcdir)/PMac_Core99 $(DESTDIR)$(sysconfdir)/power/
	@if (test -d $(DESTDIR)$(sysconfdir)/apm); then \
		$(INSTALL_SCRIPT) $(srcdir)/pwrctl-wrapper $(DESTDIR)$(sysconfdir)/apm/; \
	fi;
	
