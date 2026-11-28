######################################
#
# mod-spliceshifter: Splice Shifter (one plugin, Search switch: Spread / Classic)
# https://github.com/mod-audio/mod-splice-shifter
#
######################################

MOD_SPLICESHIFTER_VERSION = 4b1f7b04ca8740ebf9790c96c90f9e15404f1286
MOD_SPLICESHIFTER_SITE = $(call github,mod-audio,mod-splice-shifter,$(MOD_SPLICESHIFTER_VERSION))
MOD_SPLICESHIFTER_BUNDLES = mod-spliceshifter.lv2

MOD_SPLICESHIFTER_TARGET_MAKE = $(TARGET_MAKE_ENV) $(TARGET_CONFIGURE_OPTS) $(MAKE) NOOPT=true -C $(@D)/SpliceShifter

define MOD_SPLICESHIFTER_BUILD_CMDS
	$(MOD_SPLICESHIFTER_TARGET_MAKE)
endef

define MOD_SPLICESHIFTER_INSTALL_TARGET_CMDS
	$(MOD_SPLICESHIFTER_TARGET_MAKE) install DESTDIR=$(TARGET_DIR) INSTALL_PATH=/usr/lib/lv2
endef

$(eval $(generic-package))
