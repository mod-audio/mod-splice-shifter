######################################
#
# mod-spliceshifter-fix1: Splice Shifter, variant SpliceShifterFix1/
# https://github.com/mod-audio/mod-splice-shifter
#
######################################

MOD_SPLICESHIFTER_FIX1_VERSION = 4b1f7b04ca8740ebf9790c96c90f9e15404f1286
MOD_SPLICESHIFTER_FIX1_SITE = $(call github,mod-audio,mod-splice-shifter,$(MOD_SPLICESHIFTER_FIX1_VERSION))
MOD_SPLICESHIFTER_FIX1_BUNDLES = mod-spliceshifter-fix1.lv2

MOD_SPLICESHIFTER_FIX1_TARGET_MAKE = $(TARGET_MAKE_ENV) $(TARGET_CONFIGURE_OPTS) $(MAKE) NOOPT=true -C $(@D)/SpliceShifterFix1

define MOD_SPLICESHIFTER_FIX1_BUILD_CMDS
	$(MOD_SPLICESHIFTER_FIX1_TARGET_MAKE)
endef

define MOD_SPLICESHIFTER_FIX1_INSTALL_TARGET_CMDS
	$(MOD_SPLICESHIFTER_FIX1_TARGET_MAKE) install DESTDIR=$(TARGET_DIR) INSTALL_PATH=/usr/lib/lv2
endef

$(eval $(generic-package))
