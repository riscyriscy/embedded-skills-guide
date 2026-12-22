SUMMARY = "A character device that counts reads, built as a kernel module"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "\
    file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6 \
"

inherit module

# Copy both files from examples/linux/module into files/ beside this recipe.
SRC_URI = "file://Makefile file://sfw_counter.c"
S = "${WORKDIR}"

# Load the module at boot, with its parameter.
KERNEL_MODULE_AUTOLOAD = "sfw_counter"
KERNEL_MODULE_PROBECONF = "sfw_counter"
module_conf_sfw_counter = "options sfw_counter start=100"
