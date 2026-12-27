#!/bin/sh
# Runs the driver's sampling code against a simulated switch, with faults injected.
cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
sed -n '/^#define MPT_SEQUENCE/,/^static int pex_read_string/p' ../src/pex88096_hwmon.c | sed '$d' > "$T/body.h"
gcc -Wall -Wno-unused -I"$T" -o "$T/sim" sim.c && "$T/sim"
