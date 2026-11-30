SUMMARY = "Drives one GPIO line through the character device"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "\
    file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302 \
"

SRC_URI = "file://gpio_line.c"
S = "${WORKDIR}"

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} -o gpio_line gpio_line.c
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 gpio_line ${D}${bindir}/gpio_line
}
