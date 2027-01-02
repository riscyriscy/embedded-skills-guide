#!/bin/bash
# MISRA C:2012 checks of cppcheck for the application files. The SDK is adopted code: its findings are
# not reported, the findings that a macro of the SDK causes inside the application files are.
# Deviations are inline comments of the form "// cppcheck-suppress <rule> ; DEV-<number>".
cd "$(dirname "$0")" || exit 1
cppcheck --addon=misra --enable=style --inline-suppr -q -Isdk \
    --suppress='misra-c2012-*:sdk/*' \
    --template='{file}:{line}:{column}: {id}' app 2>&1 | grep 'misra-c2012' | sort -t: -k1,1 -k2,2n
