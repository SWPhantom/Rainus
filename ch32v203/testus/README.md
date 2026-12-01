# Testus: Rainus contact simulator

Testus is separate firmware for a second MuseLab nanoCH32V203 v1.1. It pulls
Rainus's inputs low with open-drain outputs, then releases them. It does not
simulate the gauge's mechanical movement or contact bounce. Do not use this
firmware on the Rainus logging board.

## Wiring and power

Flash Testus while it is disconnected from Rainus. Disconnect all power before
wiring. Identify each pin on the actual board; do not rely only on its position.
The defaults in `testus.c` are:

| Rainus | Testus | Purpose |
| --- | --- | --- |
| GND | GND | Shared ground |
| 5V_USB | 5V_USB | Shared USB supply |
| A0 / PA0 | A10 / PA10 | Simulated rain tip |
| A2 / PA2 | A12 / PA12 | Simulated service button |

Connect a single regulated 5 V USB supply to **Rainus USB1**. Disconnect the
Rainus battery and leave both Testus USB ports unplugged. Testus A12 is also
connected to the board's USB2 data signal; keep USB2 disconnected while it is
used as an output. Never connect 5 V to an A0/A2 signal pin, and do not connect
a second supply to the linked 5 V rail. Both boards must remain powered for
the run. Disconnect power before changing the wiring or removing the SD card.

The GPIO link is not galvanically isolated. The test does not measure battery
runtime or prove safe behavior with one board powered and the other unpowered.
The first hardware trial must verify this wiring and the flash patterns.

## Configure and deploy

Edit the configuration block near the top of `testus.c`, then rebuild and
flash. `TIP_OUTPUT_PIN` and `FLUSH_OUTPUT_PIN` select the Testus pins. Avoid
pins connected to peripherals, the LED, the programming connection, or other
external hardware. Debug pin overrides are disabled by Testus; USB ISP is the
intended programming path. The two signal outputs must use different pins.

The pattern is an array of `{ delay_ms, TIP }` or `{ delay_ms, FLUSH }` entries.
The delay is from the previous pulse's falling edge to this pulse's falling
edge, including the transition from the end of an array to its start. The
entire array repeats `TESTUS_REPEATS` times. For example:

```c
static const pattern_entry_t pattern[] = {
    { 5000u, TIP },
    { 5000u, TIP },
    { 2000u, FLUSH },
};
```

This example sends two tips and one flush per repetition. Set delays at least
as long as `PULSE_MS`; an invalid pattern flashes the LED rapidly and sends no
pulses. Rainus independently ignores falling edges on the same input less
than 100 ms apart. Allow enough time for Rainus's SD operations, especially
when sending repeated flushes. LED activity can lag behind tightly spaced
events; it never controls pulse timing.

The defaults are a 100 ms pulse, a 10-second startup delay, five startup
flushes 2 seconds apart, then `{ 5000u, TIP }` repeated 5,760 times, followed
2 seconds later by one final flush. The first tip occurs 5 seconds after the
fifth startup flush. The diagnostic LED sequence is included in the startup
delay, which begins just after the firmware initializes.
The 5,760th tip is eight hours after the fifth startup flush, and the final
flush follows 2 seconds later. Adjust the config block for other tests.

With only the intended Testus board connected to the computer, use USB1, hold
BOOT, press and release RST, and release BOOT. From this directory:

```sh
# Four-tip trial; overrides the repeat count in the configuration block.
TESTUS_REPEATS=4 ./deploy.sh

# After validating the trial, flash the source's default 5,760 repetitions.
./deploy.sh
```

If ch32fun is not at `../../../ch32fun`, set `CH32FUN_ROOT` to its absolute
path. Each deploy rebuilds before flashing. The script identifies the MCU
model, not the individual board: make certain only Testus is in ISP mode.
Disconnect USB from Testus before connecting it to Rainus and shared power.

## Run and inspect

1. Use a spare FAT16/FAT32 card with a fresh `RAINLOG.TXT`, and record the
   start time. With power off, connect the four wires above and insert the card.
2. Power the boards from Rainus USB1. Testus shows two long startup flashes.
   After the startup delay, it sends five flushes. During the sequence its LED
   blinks once per tip and twice per flush. After the final indication, three
   blinks repeat every 5 seconds to show completion. Continuous rapid flashes
   indicate an invalid pattern, not completion.
3. Wait for completion and allow Rainus to finish its final save. If enabled,
   Rainus gives two success flashes after a manual flush. Testus completion
   only indicates what it sent; it is not an acknowledgment from Rainus.
4. Disconnect power before removing the card. Inspect the log: the short trial
   should contain four tip rows and six collection markers; the default long
   run should contain 5,760 tip rows and six markers. Check tip spacing and
   elapsed time against a trusted clock, allowing for clock drift.

Any reset or power interruption invalidates the run. A completed count alone
does not prove that timestamps or the physical rain gauge are correct.

### What to expect in the four-tip trial

First flash with `TESTUS_REPEATS=4 ./deploy.sh`, then disconnect Testus's USB
and wire both boards as described above. Times below are approximate seconds
after applying shared power. Testus starts its timer just after initialization.

| Time | Testus action | Testus blue LED |
| --- | --- | --- |
| At startup | Startup diagnostic | Two long flashes |
| About 10, 12, 14, 16, 18 s | Five A2 pulses | Two quick flashes for each pulse |
| About 23, 28, 33, 38 s | Four A0 pulses | One quick flash for each pulse |
| About 40 s | Final A2 pulse | Two quick flashes |
| After the final indication | Test finished | Three quick flashes, repeating every 5 s |

Rainus's blue LED should also give two brief flashes after each A2 save if its
LED indications are enabled. Those flashes can occur later than Testus's A2
indication while Rainus processes its queue and writes the card. Automatic tip
capture does not flash the Rainus LED. Repeating error flashes indicate a
Rainus fault, not a success acknowledgment. Testus cannot detect that fault.

Once Testus shows its repeating completion pattern and Rainus has finished its
final acknowledgment, power both boards off before removing the card. With an
initially absent or empty `RAINLOG.TXT`, expect **one header, five startup
markers, four tip rows, and one final marker**, in that order. This example uses
illustrative Unix timestamps and a made-up chip ID; your values will differ:

```csv
chip_id,event_unix_utc,build_unix_utc
,1800000000,
,1800000002,
,1800000004,
,1800000006,
,1800000008,
0123456789ABCDEF01234567,1800000013,1799990000
0123456789ABCDEF01234567,1800000018,1799990000
0123456789ABCDEF01234567,1800000023,1799990000
0123456789ABCDEF01234567,1800000028,1799990000
,1800000030,
```

Markers have empty first and third columns. Each tip row has Rainus's chip ID,
the tip's event timestamp, and the Rainus firmware build timestamp. Check for
roughly 2 seconds between startup markers, 5 seconds between tip timestamps,
and 2 seconds from the last tip to the final marker. The two boards have
independent clocks and Rainus logs whole seconds, so allow for rounding and
clock drift. Missing, extra, or out-of-order rows mean the trial needs
investigation before the overnight run.

To verify the scheduler on the host and build the firmware without flashing:

```sh
make test
make -B build
```

Host tests exercise the four-tip and 5,760-tip default sequences. They do not
test the actual GPIO electrical behavior, clock accuracy, USB power, SD card,
or Rainus hardware.
