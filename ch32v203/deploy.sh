#!/bin/sh
# Build with the computer's current UTC time, then flash one board through
# USB's ISP (In-System Programming) bootloader. BOOT/RST enters that mode.
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$script_dir"
fun_root=${CH32FUN_ROOT:-../../ch32fun}
programmer="$fun_root/minichlink/minichlink"
# Plain ./deploy.sh uses the working STOP logger. STANDBY requires an
# explicit SLEEP_MODE=standby override to reproduce the failed experiment.
sleep_mode=${SLEEP_MODE:-stop}
# Match the Makefile defaults: low-power STOP for field firmware, normal
# for the always-awake USB debug build. An explicit STOP_POWER wins.
if [ "${DEBUG_USB:-0}" = 1 ]; then
    stop_power=${STOP_POWER:-normal}
else
    stop_power=${STOP_POWER:-low}
fi
case "${SD_ENABLED:-1}" in
    1) firmware=rainus ;;
    0) firmware=rainus_no_sd ;;
    *) echo "SD_ENABLED must be 0 or 1." >&2; exit 1 ;;
esac
case "$stop_power" in
    normal) ;;
    low|low_ram)
        if [ "${DEBUG_USB:-0}" != 0 ]; then
            echo "STOP power options require DEBUG_USB=0." >&2
            exit 1
        fi
        if [ "$stop_power" = low_ram ] && [ "${SD_ENABLED:-1}" != 0 ]; then
            echo "The low-voltage RAM experiment requires SD_ENABLED=0." >&2
            exit 1
        fi
        firmware="${firmware}_${stop_power}"
        ;;
    *) echo "STOP_POWER must be normal, low or low_ram." >&2; exit 1 ;;
esac
# STANDBY uses its own binary and normal-voltage RAM retention. STOP_POWER
# only chooses the regulator for STOP, so discard that filename suffix here.
case "$sleep_mode" in
    stop) ;;
    standby)
        if [ "${DEBUG_USB:-0}" != 0 ] || [ "$stop_power" = low_ram ]; then
            echo "STANDBY requires DEBUG_USB=0 and normal RAM voltage (no low_ram)." >&2
            exit 1
        fi
        if [ "${SD_ENABLED:-1}" = 0 ]; then
            firmware=rainus_no_sd_standby
        else
            firmware=rainus_standby
        fi
        ;;
    *) echo "SLEEP_MODE must be stop or standby." >&2; exit 1 ;;
esac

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

build_epoch=$(date -u +%s)
case "$build_epoch" in
    ''|*[!0-9]*) echo "Could not read the computer's Unix time." >&2; exit 1 ;;
esac
if [ "$build_epoch" -lt 1577836800 ] || [ "$build_epoch" -gt 4294967295 ]; then
    echo "Computer time is outside the supported 2020–2106 range." >&2
    exit 1
fi
printf 'Build time (UTC): %s (Unix %s)\n' "$(date -u '+%Y-%m-%d %H:%M:%S UTC')" "$build_epoch"
echo "Check that the computer clock is correct; compiling..."
printf 'Automatic batch length: %s events\n' "${LOG_BUFFER_LENGTH:-10}"
printf 'STOP power setting: %s\n' "$stop_power"
printf 'Idle sleep mode: %s\n' "$sleep_mode"
if [ "${SD_ENABLED:-1}" = 0 ]; then
    echo "NO-SD POWER DIAGNOSTIC: RTC and inputs stay on; batches are discarded, never saved."
fi
make -B build "DEBUG_USB=${DEBUG_USB:-0}" "SD_ENABLED=${SD_ENABLED:-1}" "STOP_POWER=$stop_power" "SLEEP_MODE=$sleep_mode" "LOG_BUFFER_LENGTH=${LOG_BUFFER_LENGTH:-10}" "CH32FUN_ROOT=$fun_root" "BUILD_UNIX_TIME=$build_epoch"
echo "Flashing Rainus firmware..."
"$programmer" -C isp -w "$firmware.bin" flash -b
echo "Flash complete. The board should reboot; see README.md for field and USB debug modes."
