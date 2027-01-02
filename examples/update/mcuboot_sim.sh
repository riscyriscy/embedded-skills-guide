#!/bin/bash
# Runs checks of MCUboot on the simulator that the MCUboot project ships. The simulator
# is a Rust program that links the C code of the bootloader (bootutil) to a flash in
# memory.
# Usage: examples/update/mcuboot_sim.sh <MCUboot checkout>
# The checkout is copied to build/mcuboot-sim, because the simulator needs the sources
# of mbedtls 3.6.0 in ext/mbedtls-3.6.0, a Git submodule that a Zephyr workspace leaves
# empty.
set -eu
src=${1:?usage: mcuboot_sim.sh <MCUboot checkout>}
work=${MCUBOOT_SIM_DIR:-build/mcuboot-sim}
export CARGO_TARGET_DIR=${CARGO_TARGET_DIR:-$PWD/build/mcuboot-sim-target}
if [ ! -d "$work/sim" ]; then
    mkdir -p "$work"
    cp -a "$src/." "$work/"
    rm -rf "$work/.git" "$work/ext/mbedtls-3.6.0"
    git clone -q -c advice.detachedHead=false --depth 1 --branch v3.6.0 \
        https://github.com/Mbed-TLS/mbedtls.git "$work/ext/mbedtls-3.6.0"
fi
cd "$work/sim"
version=$(awk -F' *= *' '/^(VERSION_MAJOR|VERSION_MINOR|PATCHLEVEL)/ {v = v $2 "."} \
    END {print substr(v, 1, length(v) - 1)}' ../boot/zephyr/VERSION)
echo "MCUboot $version"

# run TITLE FEATURES TEST...: the tests build the C code with the options of FEATURES.
# A run that fails sets failed, and the script ends with that status.
failed=0
run() {
    local title=$1 features=$2
    shift 2
    echo "== $title"
    local log
    log=$(cargo test --release --features "$features" -- --test-threads=1 --exact "$@" 2>&1) || failed=1
    printf '%s\n' "$log" |
        grep -E '^test [a-z_]+ \.\.\.|^ok$|^FAILED$' |
        sed 's/ \.\.\. \[ERR\]/ ...\n[ERR]/' || failed=1
}

run "swap mode, ECDSA P-256 signatures" sig-ecdsa \
    bad_secondary_slot basic_revert norevert
run "overwrite mode with downgrade prevention" \
    "sig-ecdsa overwrite-only downgrade-prevention" downgrade_prevention
run "security counter in the hardware" "sig-ecdsa hw-rollback-protection" \
    hw_prot_failed_security_cnt_check hw_prot_missing_security_cnt
exit "$failed"
