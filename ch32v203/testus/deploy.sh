#!/bin/sh
# Build and flash Testus through the intended board's USB1 ISP bootloader.
set -eu
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$script_dir"
fun_root=${CH32FUN_ROOT:-../../../ch32fun}
programmer="$fun_root/minichlink/minichlink"

if [ "${TESTUS_REPEATS+x}" = x ]; then
    case "$TESTUS_REPEATS" in
        ''|0|0*|*[!0-9]*) echo "TESTUS_REPEATS must be a positive decimal integer without leading zeroes." >&2; exit 1 ;;
    esac
    if [ "${#TESTUS_REPEATS}" -gt 10 ] || [ "$TESTUS_REPEATS" -gt 4294967295 ]; then
        echo "TESTUS_REPEATS must not exceed 4294967295." >&2
        exit 1
    fi
fi
if [ ! -f "$fun_root/ch32fun/ch32fun.mk" ]; then
    echo "Cannot find ch32fun at $fun_root; set CH32FUN_ROOT to its path." >&2
    exit 1
fi
make -C "$fun_root/minichlink" minichlink
echo "Checking for a CH32V203 in USB ISP bootloader mode..."
if info=$("$programmer" -C isp -i 2>&1); then
    printf '%s\n' "$info"
else
    printf '%s\n' "$info" >&2
    echo "Enter bootloader mode: hold BOOT, press and release RST, release BOOT." >&2
    exit 1
fi
case "$info" in
    *"Detected CH32V203"*) ;;
    *) echo "The programmer did not identify a CH32V203; not flashing." >&2; exit 1 ;;
esac
printf 'Pattern repeats: %s\n' "${TESTUS_REPEATS:-source default}"
make -B build "CH32FUN_ROOT=$fun_root"
echo "Flashing Testus firmware..."
"$programmer" -C isp -w testus.bin flash -b
echo "Flash complete. Disconnect USB before wiring the test setup."
