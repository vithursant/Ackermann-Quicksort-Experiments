#!/bin/sh
# Print the machine and toolchain the benchmarks ran on.
PYTHON=${PYTHON:-python3}
CC=${CC:-cc}
echo "date:     $(date -u '+%Y-%m-%d %H:%M UTC')"
echo "os:       $(uname -srm)"
if [ "$(uname -s)" = Darwin ]; then
    echo "cpu:      $(sysctl -n machdep.cpu.brand_string)"
else
    echo "cpu:      $(grep -m1 'model name' /proc/cpuinfo 2>/dev/null | cut -d: -f2- | sed 's/^ *//')"
fi
echo "compiler: $($CC --version 2>/dev/null | head -n 1)"
echo "cflags:   ${CFLAGS:--O2} -std=c11"
echo "python:   $($PYTHON -c 'import sys; print(sys.version.split()[0], sys.implementation.name)')"
