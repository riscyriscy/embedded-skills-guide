GPIO_LINE_VERSION = 1.0
GPIO_LINE_SITE = $(BR2_EXTERNAL_SENSORFW_PATH)/package/gpio-line/src
GPIO_LINE_SITE_METHOD = local
GPIO_LINE_LICENSE = MIT

define GPIO_LINE_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		-o $(@D)/gpio_line $(@D)/gpio_line.c
endef

define GPIO_LINE_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/gpio_line $(TARGET_DIR)/usr/bin/gpio_line
endef

define HOST_GPIO_LINE_BUILD_CMDS
	$(HOSTCC) $(HOST_CFLAGS) $(HOST_LDFLAGS) \
		-o $(@D)/gpio_line $(@D)/gpio_line.c
endef

define HOST_GPIO_LINE_INSTALL_CMDS
	$(INSTALL) -D -m 0755 $(@D)/gpio_line $(HOST_DIR)/bin/gpio_line
endef

$(eval $(generic-package))
$(eval $(host-generic-package))
