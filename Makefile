VARIANTS = SpliceShifter SpliceShifterFix1 SpliceShifterFix2

all:
	for v in $(VARIANTS); do $(MAKE) -C $$v || exit 1; done

install: all
	for v in $(VARIANTS); do $(MAKE) -C $$v install || exit 1; done

clean:
	for v in $(VARIANTS); do $(MAKE) -C $$v clean; done
	$(MAKE) -C test clean

check:
	for v in $(VARIANTS); do $(MAKE) -C test clean run V=$$v || exit 1; done

.PHONY: all install clean check
