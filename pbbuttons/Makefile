
PROJECTS = pbbuttonsd gtkpbbuttons


all: $(PROJECTS)

$(PROJECTS): stamp
	@for prj in $(PROJECTS); do \
	  @if test -d $prj; then \
	    cd $prj; \
	    echo -e "\nMake $prj...\n"; \
	    $(MAKE); \
	    cd ..; \
	  fi; \
	done

clean:
	@for prj in $(PROJECTS); do \
	  if test -d $$prj; then \
	    cd $$prj; \
	    $(MAKE) clean; \
	    cd ..; \
	  fi; \
	done