# Builds the module against a configured and built kernel tree.
# Usage: make KDIR=<kernel tree> ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
# The Yocto class module passes the kernel tree in KERNEL_SRC and calls the target modules_install.
KERNEL_SRC ?= /lib/modules/$(shell uname -r)/build
KDIR ?= $(KERNEL_SRC)

obj-m += sfw_counter.o
ccflags-y += -g # debug info for addr2line and faddr2line

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

modules_install:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules_install

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
