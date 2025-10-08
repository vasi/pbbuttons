# pbbuttons - Apple PowerBook helpers for Linux

pbbuttons is a suite of helpers for running Linux on Apple PowerPC laptops: PowerBooks and iBooks. The pbbuttonsd daemon handles:

* Sleep, and lid-close monitoring
* Power management
* Special keys (eject, volume, brightness)

This repo has been collated from:
* The old [SourceForge project](https://sourceforge.net/projects/pbbuttons/), converted from CVS to git
* Patches from [the last Debian snapshot](https://snapshot.debian.org/package/pbbuttonsd/0.8.1a-2/)
* A patch of mine to allow it to build with modern compilers

I've not verified that all functionality works, but at least some of `pbbuttonsd` does work on ArchPower. Some functionality is definitely not the best way to do things anymore, eg: we have better ways to handle backlights with logind nowadays.

I've not checked at all if the other programs here (gtkpbbuttons and powerprefs) work. They probably don't. If you want to run pbbcmd, I recommend using the one inside the pbbuttonsd directory, the one at the top-level is deprecated.

This mostly exists as an archive, so I can understand how to interoperate with the PMU and other PowerPC Linux features.
