######################################
#
# mod-spliceshifter-fix2: Splice Shifter, variant SpliceShifterFix2/
# https://github.com/mod-audio/mod-splice-shifter
#
######################################

MOD_SPLICESHIFTER_FIX2_VERSION = 4b1f7b04ca8740ebf9790c96c90f9e15404f1286
MOD_SPLICESHIFTER_FIX2_SITE = $(call github,mod-audio,mod-splice-shifter,$(MOD_SPLICESHIFTER_FIX2_VERSION))
MOD_SPLICESHIFTER_FIX2_BUNDLES = mod-spliceshifter-fix2.lv2

MOD_SPLICESHIFTER_FIX2_TARGET_MAKE = $(TARGET_MAKE_ENV) $(TARGET_CONFIGURE_OPTS) $(MAKE) NOOPT=true -C $(@D)/SpliceShifterFix2

define MOD_SPLICESHIFTER_FIX2_BUILD_CMDS
	$(MOD_SPLICESHIFTER_FIX2_TARGET_MAKE)
endef

define MOD_SPLICESHIFTER_FIX2_INSTALL_TARGET_CMDS
	$(MOD_SPLICESHIFTER_FIX2_TARGET_MAKE) install DESTDIR=$(TARGET_DIR) INSTALL_PATH=/usr/lib/lv2
endef

$(eval $(generic-package))
