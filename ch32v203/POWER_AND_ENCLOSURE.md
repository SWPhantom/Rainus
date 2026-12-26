# Power and enclosure investigation

These are design and test notes, not a field-ready power design. Numbers from a
chip or battery datasheet are not a measurement of the complete logger. The
default field firmware requests STOP with the MCU's low-power regulator and
normal RAM retention voltage between events. Bench comparisons
below showed reduced idle current while retaining switch wake; long-term
deployment reliability remains unverified. It leaves the SD card powered.
The optional USB diagnostic build keeps the MCU and USB awake.

## Idle-current results at a glance

These are user-reported, approximate **whole-board** idle currents, including
the board regulator and any inserted card. The historical Gigastone tests
used PPK2 at the 5 V header; the November 27–28 reports followed the same
requested setup but did not always restate voltage or card model. These are settled
readings after startup/activity, not startup peaks or charge measurements.

| Firmware / sleep configuration | SD card | RTC and sensor wake | Settled idle current |
| --- | --- | --- | ---: |
| **Minimal STANDBY, no SD initialization, RAM retention off** | **Absent** | **Both off** | **32 µA** |
| Same minimal STANDBY | Gigastone 32 GB, uninitialized | Both off | ~1,000 µA |
| Initialize card, then STANDBY | Gigastone 32 GB | Both off | 1,140 µA |
| Initialize card, then STOP with normal internal regulator | Gigastone 32 GB | Both off | 1,100 µA |
| Same STOP test, with logger-like GPIO settings | Gigastone 32 GB | Both off | 1,090 µA |
| Earlier normal logger, before WFE sleep-sequence correction | Gigastone 32 GB | Both enabled | 1,950 µA |
| Temporary WFI logger experiment | Gigastone 32 GB | RTC enabled; PA0 wake failed | 1,070 µA |
| Corrected WFE logger experiment | Gigastone 32 GB | Both enabled; PA0 wake worked | 1,050 µA |
| Normal logger with corrected WFE sequence | Gigastone 32 GB | Both enabled; PA0 wake worked | ~1,100 µA |
| Normal STOP logger, card removed after initialization (Nov. 27) | Absent during reading | Both enabled | ~125 µA |
| No-SD diagnostic, normal STOP setting (Nov. 27) | Absent | Both enabled in firmware | ~125 µA |
| Same no-SD diagnostic | Inserted, but never initialized/used | Both enabled in firmware | ~225 µA |
| No-SD STOP, low-power internal regulator (Nov. 28) | Absent | PA0 activity observed; controlled A2 clock/RAM check passed | ~73 µA |
| No-SD STOP, low-power regulator plus low-voltage RAM (Nov. 28) | Absent | A2 clock/RAM check passed; returned to idle | ~72 µA |
| Full SD logger, low-power regulator and normal RAM voltage (Nov. 28) | Eastbull 4 GB | Both enabled; SD data verified | ~173 µA |
| Experimental retained-RAM STANDBY build (Nov. 30) | Card model not restated | A0 restarts application; batching fails | ~145 µA between restarts |

The **32 µA** row is the requested "start up, then immediately enter
STANDBY" experiment. It performs chip/GPIO setup, gives one 100 ms blue LED
flash, stops the RTC and low-frequency oscillators, disables sensor wake and
SysTick, puts GPIOs in analog-input mode, and enters STANDBY without RAM
retention. The LED remains off. The exact program is
[`power_floor/power_floor.c`](power_floor/power_floor.c); build/restore
instructions are in the [README](README.md#standby-power-floor-experiment).

At the measured 5 V input, 32 µA is **160 µW = 0.16 mW**. This is the
complete powered board's settled standby baseline, not the isolated MCU or
the PCB support components alone. **Startup charge/energy for this diagnostic
has not been measured**, so it is not yet a full repeated-boot energy budget.

The 125 µA and 32 µA tests also differ in RTC, RAM retention, pin configuration
and wake circuitry; their difference is not an RTC-only measurement. Wake
results for the November 27 no-SD diagnostic have not yet been reported.
The lower-power STOP configurations now have reproducible diagnostic builds;
the regulator-only build measured 73 µA before an A2-triggered RTC fault.
A controlled retest after ten seconds of untouched idle passed the coarse
RTC-progress and RAM-pattern checks; the original fault's cause is unconfirmed.
The low-voltage RAM variant measured 72 µA, passed its A2 check and returned
to idle. The 1 µA difference between the two low-power settings has not been
established as a repeatable RAM-voltage saving.

For other card models, see the November 13 comparison table in the
[devlog](../devlog.md). For event/write charge rather than idle current, see
the [batch-charge table and model](#measured-batch-charges-and-runtime-model--2026-11-26).

## Board power and SD

The published [nanoCH32V203 v1.1 schematic](https://github.com/wuxx/nanoCH32V203/blob/master/hardware/nanoCH32V203.pdf)
shows both header pins numbered 19 connected to `5V_USB`, with ground at pin 20.
That input goes through a fuse to an ME6211C33 regulator, whose 3.3 V output
feeds the MCU and SD socket. Use board silkscreen and a multimeter to confirm
the pins on the actual board. A regulated 5 V supply connected to `5V_USB` and
GND supplies the same input rail as USB. Do not connect a battery or other 5 V
source there while a computer's USB cable is also connected unless a designed
power-path circuit prevents reverse current.

A protected single 18650 is about 4.2 V when fully charged; the `5V_USB` rail
feeds the board's 3.3 V regulator, so it is the plausible *input* to evaluate
for a direct-cell setup, not the 3.3 V pin. This is not yet a validated battery
design: check the actual board and protection circuit, supply sag during SD
writes, the low-voltage cutoff, and the entire discharge curve. As cell voltage
falls, the regulator eventually cannot maintain 3.3 V. A regulated 5 V boost
converter is another option, but it adds its own idle current and conversion
losses. Never connect USB and the battery supply simultaneously without proper
power-path isolation.

The MCU's VDD is its main supply; VBAT supplies its RTC backup domain when the
main power is absent. The schematic shows VBAT connected to a decoupling
capacitor, with no battery or header connected. With no board modifications,
there is no provided separate VBAT battery connection. See the [WCH
datasheet](https://datasheet.lcsc.com/lcsc/2204251630_WCH-Jiangsu-Qin-Heng-CH32V203C8T6_C3001172.pdf)
for operating and backup conditions. Do not attach a fully charged 18650
directly to the 3.3 V rail or VBAT.

The onboard SD socket's VDD is wired directly to the board's 3.3 V rail; the
schematic shows no switch that firmware can use to disconnect that socket
independently. The card is therefore powered whenever the rail is powered.
Actual powered-idle current depends on the card and its state and must be
measured. Shutting off the entire board also stops the MCU and, without an
independent backup, its RTC. An external switched SD module and isolation are
an option to evaluate, but that would use a separate socket and require careful
control of power sequencing and signal backfeed.

## First measurements with the Nordic PPK2

1. Use source-meter mode, set **5.0 V**, and connect PPK2 VOUT to the verified
   `5V_USB` header pin and PPK2 GND to board GND. Power the PPK2 from the
   computer. Disconnect the board's USB cable and any other board power source
   so PPK2 is the only source. Recheck polarity before turning PPK2 output on.
   This measures the whole board at the 5 V input, including the regulator,
   card and power indicator circuitry. USB serial will not be connected.
2. With the field firmware, record startup, several minutes without closures,
   and at least 20 individual closures (including both batch writes).
   Repeat with different cards. Record mean current, voltage, peak,
   and write duration; integrate the *extra* current above idle across a full
   batch to estimate charge per event. Don't infer card-only current from this
   measurement.
3. Compare multiple card types and measure after each card has settled for
   minutes, not only immediately after a write. The firmware enters an error
   loop without a card, even when LED flashes are disabled, so its no-card
   current is not comparable to normal idle.
4. Compare the known number of closures with the SD file, including closures
   during writes, then repeat at the highest expected site event rate. Record
   supply voltage at the board during writes as well; the PPK2 current trace
   alone does not establish that a battery can hold voltage under the peaks.

The separate `power_floor/` experiment enters MCU standby with the RTC, SD
initialization, RAM retention and sensor wake disabled. It can be measured with
and without a card, unlike the logger's no-card error loop. This is a board
power-floor investigation, not a functional logger or a measurement of the
normal initialized card's idle current. See the README for flashing, recovery,
and the important RTC and card-state limitations.

On November 10, 2026, a first PPK2 Source Meter test at 5 V measured about
**32 µA without a card** and **1 mA with a Gigastone 32 GB microSD card** in
this standby experiment. A separate temporary diagnostic initialized the same
card before entering the same standby configuration and measured **1.14 mA**;
its two startup flashes confirmed initialization completed. In both tests the
RTC was off and the GPIOs were set to analog input before standby. These are
whole-board measurements; card state, pin state, and measurement variation
must be considered before attributing the difference to the card alone. The
initialized-card test does not reproduce the logger's STOP-mode pin states.
With the same initialized-card diagnostic changed from standby to STOP with
the normal regulator, the user measured approximately **1.10 mA**. That
diagnostic still had the RTC and sensor wake disabled and GPIOs set to analog
input, so it is not the normal logger. The similar standby and STOP readings
do not by themselves identify the MCU's current or the card's independent
current, and do not explain the earlier approximately 1.96 mA logger reading.
A further STOP diagnostic kept the initialized SD card's SPI pins, PA0's
pull-up and the LED pin configured like the logger instead of setting GPIOs to
analog input; the measured whole-board current was approximately **1.09 mA**.
The RTC and sensor interrupts remained off. This suggests the tested pin
configuration alone did not account for the earlier higher logger reading.
The normal field logger, reflashed with the cold-start RTC fix and the same
card, subsequently measured approximately **1.95 mA** at idle; its LED stayed
off. Unlike the diagnostics, it enables the RTC and switch wake, mounts the
filesystem, and uses WFE to request STOP. At that point, the tests had not yet
isolated which difference accounted for the roughly 0.86 mA gap.
A subsequent temporary build of the logger changed only its sleep instruction
from WFE to WFI; under the same setup it measured approximately **1.07 mA**
at idle, with no repeating LED errors. This implicates the WFE path in the
extra draw, but the WFI build did not wake for a switch closure. A separate
WFE test consumed a software event before sleeping and checked for a pending
switch edge; it measured approximately **1.05 mA** idle, flashed on closures,
and returned to that level afterward. After this WFE sequence was added to the
normal logger and flashed, the user reported approximately **1.1 mA** idle
with the same card. It has not yet been subjected to a long-duration or
controlled rapid-event loss test. A roughly 28 mA peak was also observed
during the diagnostic, but its duration and relationship to an SD write were
not independently verified.

### Normal application without SD — November 27, 2026

The user reported **125 µA idle** after starting the normal logger, letting
it sleep, then removing the SD card. The supply voltage and card were not
restated with this observation. This differs from the earlier 32 µA standby
test: the normal application keeps RTC, RAM and input wake active, and its
SPI pins/peripheral have already been configured.

For a controlled follow-up, `SD_ENABLED=0 DEBUG_USB=0 STOP_POWER=normal` builds
`rainus_no_sd.bin` from the same application. It skips SD initialization,
mount/open and all writes, and excludes the SD/FatFs/CSV sources. RTC setup,
both input interrupts, debounce, real RAM timestamp buffering and the normal
STOP sequence remain. In particular, this test does **not** also change the
MCU's internal regulator to its lower-power STOP setting.

Each full batch or A2 press discards the buffered timestamps; A2 still gives
two acknowledgment flashes. These are diagnostic acknowledgments, not proof
of saved data. With no driver initialization, SPI pins stay at their reset
configuration. The socket power rail remains on, so remove the card with
power off before measuring. After flashing, the user reported:

| Same no-SD diagnostic firmware | Settled idle current |
| --- | ---: |
| Empty socket | ~125 µA |
| Card inserted, never initialized or used by the application | ~225 µA |
| Card-dependent difference | ~100 µA |

These reports follow the requested 5 V PPK2 setup; voltage and card model
were not restated in the results. At this measurement precision, the
no-card diagnostic matches the earlier initialized-then-removed-card
observation. Skipping initialization does not remove the card's powered idle
load. With this tested card/configuration, the remaining board baseline is
about 56% of the 225 µA total, and the additional card-dependent draw is about
44%. This is a whole-board comparison, not a separately measured card-only
current. The earlier 32 µA standby test disabled RTC, RAM retention and input
wake, so its difference from 125 µA cannot be assigned to any one component.

Switch-wake behavior has not yet been reported for the new diagnostic. A
possible next comparison is the MCU's lower-power STOP regulator setting;
that setting was not changed for these measurements. See the README's no-SD
comparison instructions for reproduction and restore.

### Lower-power STOP comparisons — November 27, 2026

Prepared two additional settings in the same no-SD application. `STOP_POWER=low`
sets `LPDS=1`, selecting the MCU's low-power internal regulator during STOP,
with normal RAM retention voltage. `STOP_POWER=low_ram` also sets `RAMLV=1`
to lower that retention voltage. These settings affect the MCU, not the board's
external 3.3 V regulator. Both require `DEBUG_USB=0`; the original no-SD
comparisons also use `SD_ENABLED=0`. The regulator-only option now supports
the full SD logger as a separate experiment below. Low-voltage RAM is still
restricted to the no-SD build. Following the November 28 results, the field
default was promoted to `low`; choose `normal` explicitly to repeat the baseline.

The regulator-only build, `rainus_no_sd_low.bin`, was successfully written
through USB1 and rebooted. The low-voltage RAM build was also successfully
flashed on November 28; measurements for both settings are below.
Compare against the
**125 µA** empty-slot normal-STOP baseline, using the same 5 V PPK2 setup. RTC setup,
GPIO configuration, PA0/PA2 wake, RAM batching and the tested WFE sequence stay
in place. Each experimental build also checks a 64-byte known RAM pattern
after sleep (six repeating error flashes on a mismatch). A2 checks coarse RTC
progress, then acknowledges/discards the batch with two flashes. Leave at least
three seconds before the first A2 request and between requests; an early press
also produces the repeating two-flash RTC error. These checks are not a full
SRAM test or a clock-drift measurement, and add some work while awake.

PA0's separate `WKUP` function is not enabled here. The existing falling-edge
external interrupt/event wakes STOP with the current pull-up/switch-to-GND
wiring. Enabling dedicated STANDBY WKUP instead forces a pull-down and uses
a rising edge, requiring a suitable wiring/wake-path design. The
[WCH reference manual](https://atta.szlcsc.com/upload/public/pdf/source/20250114/3020F1FD898AACEC1298F6176560F8E0.pdf)
describes STOP options in section 2.3.3 and dedicated WKUP in section 2.4.2.
Build, measurement and restore commands are in the
[README](README.md#low-power-stop-comparisons).

### Low-power regulator results — November 28, 2026

The user measured the current `STOP_POWER=low SD_ENABLED=0 DEBUG_USB=0`
diagnostic with no SD card inserted:

| Measurement window | Reported current | Duration | Charge |
| --- | --- | ---: | ---: |
| Settled idle, before A2 fault | 73 µA | — | — |
| A0-to-GND activity | 165.15 µA average; 492 µA peak | 49 ms | 8.09 µC total |
| A2 LED-on/error activity | 1.04 mA average/max | About 160 ms | Not separately measured |

Idle fell by **52 µA (41.6%)** relative to the previous 125 µA empty-slot
normal-regulator STOP test. The A0 window includes baseline consumption:
subtracting `73 µA × 0.049 s = 3.58 µC` leaves about **4.51 µC extra charge**
for that activity. This diagnostic has no SD writes, so these are not complete
logger event/write costs or a validated deployment power budget.

After A2, the user confirmed that pairs of flashes **keep repeating without
further presses**. That is the terminal RTC error, not the one-time successful
A2 acknowledgment. Code 2 currently combines RTC synchronization/backwards-time
faults with the diagnostic's minimum-elapsed-time check, so the exact cause
is not yet isolated. In a controlled retest, the user reset/power-cycled,
left both inputs untouched for ten seconds, then pressed A2 once. It flashed
twice and stayed off: the coarse clock-progress check and checked RAM pattern
passed after idle. This is consistent with closely spaced earlier A2 inputs
tripping the diagnostic's minimum-spacing rule, but does not prove the original
cause or rule out an intermittent fault. RTC accuracy and long-term stability
have not been measured, and the normal logger's STOP setting is unchanged.

The user also reported `0.980 µA` between error flashes. The unit/selection
has not been confirmed; it is not used as a settled sleep measurement. The
terminal error path uses blocking delays and does not call STOP between flashes.

After the controlled retest passed, the user entered USB1 bootloader mode and
`rainus_no_sd_low_ram.bin` was successfully written; the programmer reported
"Image written" and rebooted the board. Requested the same empty-slot 5 V
PPK2 idle measurement, then PA0 activity and a well-spaced A2 acknowledgment
check. The resulting measurements and successful A2 check are recorded below.

### Low-voltage RAM results — November 28, 2026

The user measured `STOP_POWER=low_ram SD_ENABLED=0 DEBUG_USB=0` with no SD
card inserted, following the same requested 5 V PPK2 procedure:

| Measurement window | Average current | Peak current | Total charge |
| --- | ---: | ---: | ---: |
| Settled idle | 72 µA | — | — |
| A0-to-GND activity | 163 µA | 481 µA | 8.5 µC |
| A2-to-GND acknowledgment | 950 µA | 1.12 mA | 231 µC |

The user confirmed **two A2 flashes, then off, with current returning to idle**.
The diagnostic's coarse RTC-progress check and checked 64-byte RAM pattern
therefore passed in this trial. These are short bench checks, not complete
SRAM coverage or long-term timekeeping/retention tests.

Compared with normal-regulator STOP at 125 µA, the 72 µA result is **53 µA
(42.4%) lower**. Compared with low-power regulator / normal RAM voltage at
73 µA, the additional reduction is just **1 µA (1.4%)**. These single reports
do not establish that the small difference is repeatable rather than run-to-run
or measurement variation. The clear observed improvement is enabling the
low-power STOP regulator. A full SD logger with the regulator-only setting
was subsequently flashed for the next comparison below.

Durations were not reported for these new event windows. If average current
and charge cover the same selections, `duration = charge / average current`
implies about **52 ms for A0** and **243 ms for A2**. Subtracting the 72 µA
baseline over those inferred windows gives about **4.75 µC extra for A0** and
**213 µC extra for A2**. These are estimates, not separately measured charge
selections. A2 includes its two LED acknowledgment flashes and no SD write;
do not assign that charge to every rain tip or use it as an SD flush budget.
The diagnostic still discards all buffered timestamps.

### Full SD logger with low-power regulator — November 28, 2026

Added `SD_ENABLED=1 DEBUG_USB=0 STOP_POWER=low` support, producing a separate
`rainus_low.bin`. It keeps normal RAM retention voltage and the existing
RTC/WFE/input/SD logic, selecting the low-power MCU regulator only for STOP.
The explicit normal RAM-voltage setting also clears a retained `RAMLV` bit
left by the preceding low-RAM experiment. The temporary no-SD RAM-pattern and
A2 clock-spacing checks are excluded; A2 resumes normal manual-save behavior.
No SD power switching is involved.

Built and flashed this full logger at **32 events per automatic save**. The
programmer reported the image written and rebooted the CH32V203 after the user
re-entered bootloader mode. The first attempt could not find the programmer
and did not start a flash. Existing normal-regulator builds and both no-SD
low-power diagnostics remain available.

Requested the same low-idle SD card and 5 V PPK2-only supply, measuring idle,
32-event automatic-write charge/duration and return to sleep, followed by a
three-event partial batch saved via A2. Asked for SD row/collection-marker
verification and a known pause between tips to check recorded time spacing.
The user subsequently reported **Eastbull 4 GB, 173 µA idle**, about **10 µC
per A0 activity**, and two manual A2 writes with SD data verified:

| A2 operation | Average current | Peak current | Duration | Total charge |
| --- | ---: | ---: | ---: | ---: |
| Fresh card | 10.3 mA | Not reported | 570 ms | 5.9 mC |
| Later write after a couple of logs | 10.13 mA | 26 mA | 414 ms | 4.19 mC |

The current × duration products (5.871 and 4.194 mC) agree with the reported
charges. These are whole-board manual-save windows; the buffered event counts
and whether the windows include A2 acknowledgment flashes were not specified.
A2 also writes a collection marker. Neither window is a confirmed full
32-event automatic batch, so neither replaces the earlier batch-charge fit.
The A0 selection duration was not reported, preventing an idle-overlap
correction to its ~10 µC charge.

The earlier Eastbull row in the devlog records 232 µA idle; comparing those
reports gives **59 µA (25.4%) lower** idle current. The earlier row's complete
firmware/supply settings were not restated, so this is not a controlled
regulator-only A/B measurement. Relative to the separate earlier 225 µA
good-card reference, the reduction is 52 µA. The difference from the 73 µA
no-SD low-regulator result is about 100 µA of card-dependent whole-board draw.

The user affirmed the post-write return-to-idle check and normal timestamp
progression, then supplied the complete CSV. It contains **35 sensor rows and
one collection marker**, all with three fields. Sensor rows have one chip ID
(`CDABF97A0FBCD5E239E339E3`) and build time (`1795853647`). Their timestamps
never decrease, including gaps of **45 and 54 seconds**. The final marker is
`,1795853847,`. This supports clock progress across idle, not clock accuracy
or long-term drift performance.

The record count is consistent with a 32-event automatic save followed by
three events saved through A2. The final three sensor times are 1795853840,
1795853843 and 1795853843. The CSV itself does not identify which measured
electrical window corresponds to a full automatic batch; the charge figures
above remain recorded as the user's A2 measurements.

The functional power change from the earlier full logger is the MCU's internal
regulator selection **during STOP**, normal (`LPDS=0`) to low-power (`LPDS=1`).
STOP/WFE sleeping, RTC, normal-voltage retained RAM, 8 MHz awake clock, SD power,
append logic and A2 behavior continue as before. The board's external 5 V-to-3.3 V
regulator is unaffected. The current flash explicitly uses 32-event batches;
Makefile/deploy now default to ten events and `STOP_POWER=low` for field builds.
Use `LOG_BUFFER_LENGTH=32` to reproduce the current board's batch setting.

Debounce remains 100 ms since the previous accepted closure. Multiple accepted
closures can share a one-second CSV timestamp, so the repeated seconds alone
do not establish contact bounce. The user deferred rain-gauge validation.
Reproduction and restore commands are in the
[README](README.md#full-sd-logger-with-low-power-stop-regulator).

### Low-power regulator adopted as default — November 28, 2026

After the successful Eastbull SD/idle tests and timestamp/collection-marker
verification, the user requested the regulator-only option as the firmware
default. Plain field builds and `./deploy.sh` now select `STOP_POWER=low`
(`LPDS=1`, normal RAM voltage) and produce `rainus_low.bin`. The current board
already runs this setting with 32-event batches; no additional flash is needed
to change the defaults for future builds.

`DEBUG_USB=1` automatically defaults to `normal` and remains awake for serial
access. Explicit `STOP_POWER=normal` still reproduces the original STOP
regulator baseline. Low-voltage RAM remains an explicit no-SD diagnostic;
its extra checks do not run in the field logger. Automatic batches still
default to ten; `LOG_BUFFER_LENGTH=32 ./deploy.sh` reproduces the latest test.

### Retained-RAM STANDBY logger experiment — November 28, 2026

The user reported that Rainus and Testus logged the expected overnight event
count using USB-C shore power. Exact counts, duration and firmware build ID
were not supplied; do not substitute Testus's source-default count as a measured
result. This is useful repeated-event evidence for that powered run, not a
battery-current measurement or proof of STANDBY operation.

The only previous STANDBY tests were non-logging floors with RTC and input wake
off. Added a full application variant, `SLEEP_MODE=standby`, producing
`rainus_standby.bin`. It requests event wake without resetting, using the
existing PA0/PA2 falling-edge events rather than the dedicated rising-edge
WKUP input. `PWR_CTLR.R2KSTY` (bit 16) requests all 20 KB RAM retained on the
CH32V203C8T6 / D6 variant, despite the bit name referring to 2 KB on other chips.
The RTC remains running; the SD card remains powered and initialized. Normal
RAM voltage is used for this first comparison.

The basis is the [WCH reference manual](https://atta.szlcsc.com/upload/public/pdf/source/20250114/3020F1FD898AACEC1298F6176560F8E0.pdf),
sections 2.3.4 and 2.4.1. Wake and retention must still be verified on this
board. Two long startup flashes should appear only once; their recurrence
after each input would indicate rebooting. A known 64-byte RAM pattern is
checked on wake, with repeating error 6 on mismatch. This does not fully test
SRAM. No artificial minimum interval is imposed on A2; it saves a partial
batch/marker and gives its normal two short success flashes.

The build uses 32-event batches. Nine STOP/STANDBY/SD/USB configurations build,
host event/chip-ID/FAT tests pass, and invalid STANDBY debug/low-RAM combinations
are rejected. The SD STANDBY binary uses 9,068 bytes flash and 1,156 bytes static
RAM. The default field mode remains low-power STOP. The user subsequently
flashed this build; the November 30 failure results are below. PPK2 tests must disconnect
Testus entirely so its powered draw or signal wiring does not affect the reading.
See the [README](README.md#experimental-standby-logger-with-ram-retained)
for build, measurement and restore commands.

### STANDBY trial restarts on each input — November 30, 2026

The user built/deployed `SLEEP_MODE=standby LOG_BUFFER_LENGTH=32` and reported:

| Window | Average current | Peak current | Duration | Total charge |
| --- | ---: | ---: | ---: | ---: |
| Idle between input activity | 145 µA | Not reported | — | — |
| Each A0 closure | 3.01 mA | 12.75 mA | ~1.75 s | 5.32 mC |

No distinct change was observed at 32 inputs. The user then confirmed that
**two long startup flashes recur on every A0 closure**. This identifies
application restart rather than the intended resume at the wait instruction.
The startup flashes alone occupy one second, followed by RTC/SD setup. ch32fun
startup clears `.bss`, including `batch_count`, so physically retaining RAM
does not preserve the live application's batch across this restart. The input
that caused the restart may also be lost before interrupts are configured.

The initial non-reset-wake assumption came from shared-reference-manual 2.3.4.
However, the [CH32V203-specific datasheet, section 2.5.6](https://akizukidenshi.com/goodsaffix/CH32V203.pdf)
describes STANDBY wake generating a reset. A
[WCH-authored CH32V203 note](https://www.cnblogs.com/wchmcu/p/17732350.html)
also describes reset after external-event STANDBY wake. The observed restart
means this experiment has not demonstrated a usable retained-context path.
The precise hardware reset cause was not read; do not claim every possible
STANDBY configuration must behave identically.

If compared with the earlier 173 µA STOP reading under matching conditions,
idle savings are only 28 µA. At one input every five seconds, subtracting
idle overlap gives `(5320 - 145*1.75) = 5066 µC` extra per input and an inferred
average of `145 + 5066/5 = 1158 µA`, about **1.16 mA**, before separate SD-write
costs. This is an estimate from a single activity window, not a measured
long-run average. Card model and supply voltage were not restated in this
report. The STANDBY result is a failed logger experiment, not a deployment
power improvement. Restore `SLEEP_MODE=stop LOG_BUFFER_LENGTH=32 ./deploy.sh`.
Default STOP behavior is unchanged. Fixing reset-based STANDBY would require
a deliberate startup/state/wake-event design, not just omitting the LED flashes.

Use the [PPK2 source-meter instructions](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/measure_current_source_meter.html)
and its current and accuracy ranges. The simple average-current approximation
is `I_average = I_idle + events_per_day * Q_event / 86400`, where `Q_event` is
the extra microcoulombs per event and currents are in microamps. Use measured
event frequencies and current profiles, and verify the intended STOP state by measuring it.
For battery choices at a different voltage, use energy (integral of V times I),
including converter efficiency and quiescent draw; do not compare 5 V input mAh
directly to battery mAh.

As an optimistic illustration, 200 mAh / one year is about 23 microamps
continuous before capacity derating, cell self-discharge, and conversion loss.
A coin cell also has limited pulse delivery; SD write peaks and supply sag can
be decisive even if the long-term average meets this budget. Measure the card,
consider storage and temperature, and test throughout discharge. A reservoir
capacitor may help short bursts, but its required size, leakage and recharge
behavior depend on the measured waveform and allowable voltage sag.

For context, one [ADTEC microSD datasheet](https://www.adtec.co.jp/file/industry/Datasheet_microSD_SLC_1.pdf)
lists 73 mA typical write current and 0.14 mA typical standby under its stated
conditions. Those are examples for that card, not measured Rainus numbers or a
guaranteed instantaneous peak. The [ME6211C33 regulator datasheet](https://datasheet.lcsc.com/lcsc/Nanjing-Micro-One-Elec-%E3%80%80%E3%80%80ME6211C33M5G-N_C82942.pdf)
lists about 60 µA typical supply current at its specified test conditions. The
board schematic identifies an ME6211C33M5G, but the fitted part and actual
current need verification. Regulator draw alone could consume a substantial
part of a two-year coin-cell budget when powered through this path.

### Two-year demanding case

At one closure every five seconds continuously, the logger would receive 17,280
events/day and about 12.6 million events in two 365-day years. That's a stress
case, not an assumption that real sites run at that rate continuously. The
current approximately 48-byte CSV records would occupy about 605 MB before
filesystem overhead. The 24-character chip ID is included in that estimate.

At the **battery terminals**, an ideal 200 mAh cell supplies an average of only
11.4 microamps over two years; an ideal 2,500 mAh cell supplies 143 microamps.
These figures include no derating or safety margin. The event-energy budget must
share that allowance with continuous idle current, leakage, and conversion loss.
For example, if each event used an extra 1 mC at the measured 5 V input, the
events alone would average 200 microamps at 5 V at one event per five seconds;
this is an example, not a measured value. Compare actual battery-side energy,
not currents on opposite sides of a voltage converter.

## Measured batch charges and runtime model — 2026-11-26

User-reported whole-board bench measurements, using a breadboard button:

| Events per batch N | SD-write duration | Total write-window charge | Window charge / N |
| ---: | ---: | ---: | ---: |
| 2 | 431 ms | 2.81 mC | 1,405 µC |
| 10 | 433 ms | 3.01 mC | 301 µC |
| 20 | 474 ms | 3.23 mC | 161.5 µC |
| 32 | 503 ms | 3.44 mC | 107.5 µC |
| 64 | 666 ms | 4.80 mC | 75 µC |
| 128 | 850 ms | 6.64 mC | 51.875 µC |
| 256 | 1,288 ms | 9.95 mC | 38.867 µC |

Idle is **225 µA = 225 µC/s**. A non-write event takes **70–80 ms and 24 µC**
total charge. The model assumes the prior 5 V PPK2 setup, uses 75 ms for that
capture duration, and treats the supplied charges as totals including idle.
The latest report did not supply repeated-run variability or restate all
card/measurement-window details. A real gauge may have a different contact
duration/bounce profile. Automatic captures and writes have no LED indication;
manual acknowledgments and faults must be excluded from these comparisons.

Least-squares fits of total batch charge and duration:

```text
Q_write(N) = 2.7423804 + 0.028678393*N mC       R² = 0.99577
t_write(N) = 0.41218614 + 0.0034369083*N s     R² = 0.99679
```

Avoid double-counting idle: for each window, subtract `225 µA * duration`
before adding its excess charge to a continuously running 225 µA baseline.
The capture's excess at 75 ms is `24 - 225*0.075 = 7.125` µC. With T seconds
per event, assuming separate capture/write windows, this gives:

```text
I_average(N,T) = 225 + (35.030089 + 2649.6385/N)/T µA
I_average(N,5) = 232.00602 + 529.92770/N µA
```

If a write window includes the triggering capture, this model slightly
overcounts capture energy (about 0.006 µA at N=256, T=5). N=256 projects
234.08 µA / 1.1704 mW at 5 V. Its measured window directly gives 233.97 µA.
The fit predicts less than 0.9% further runtime gain from increasing N beyond
256 alone. Fit range: 2–256; larger values are extrapolations. The recommended
bench setting is now 256; the build/deploy defaults remain ten.

For an energy estimate, let E be pack energy in Wh, eta conversion efficiency,
and u the usable fraction of energy. At a regulated 5 V input:

```text
deployment_days = E * eta * u / (5 * I_average_in_amps) / 24
```

With eta=0.90, u=0.80 and T=5, this simplifies to
`6000*E/(232.00602 + 529.92770/N)` days. At N=256:

| Battery scenario | E | Deployment energy budget |
| --- | ---: | ---: |
| 2,500 mAh 18650 at nominal 3.7 V | 9.25 Wh | 237 days |
| 3,500 mAh 18650 at nominal 3.7 V | 12.95 Wh | 332 days |
| 3 D cells, assumed 15 Ah each at average discharge voltage 1.2 V/cell | 54 Wh | 1,384 days / 3.79 years |
| 3 D cells, assumed 12–18 Ah each at the same average voltage | 43.2–64.8 Wh | 3.03–4.55 years |

The 80% usable fraction is a planning reserve, not a measured derating. The
D-cell numbers are explicit scenarios, not guaranteed capacities. Actual
capacity depends on load, temperature and cutoff; see the manufacturer-authored
[Duracell D-cell datasheet](https://www.mouser.com/catalog/specsheets/Duracell_7-4-2023_MN1300_US_CT1_D.pdf).
No actual battery rundown, converter efficiency/idle test, or long-term
self-discharge/environmental model underlies these projections.

## Power-source shortlist — 2026-11-26

There is no demonstrated universal replacement that wins simultaneously on
price, availability, size and unattended service life. Three/four alkaline D
cells and protected 18650 packs remain reasonable baseline choices. Two
alternatives are worth comparing:

| Alternative | Reason to consider it | Route to the board / tradeoff |
| --- | --- | --- |
| Protected 21700 Li-ion pack, e.g. 5,000 mAh cells | Fewer cells/holders for a given pack energy; an incremental change from 18650s | A single cell or parallel pack needs a low-idle 5 V boost supply. A 5 Ah cell at 3.6–3.7 V stores about 18–18.5 Wh; two give 36–37 Wh. It is not automatically a better price or weight per Wh. |
| Industrial primary lithium-thionyl chloride D cell, e.g. ER34615H | Much more energy per cell/gram than alkaline D; one cell can approach the energy of our modeled three-alkaline-D pack | Non-rechargeable; needs a 5 V boost supply and verification of startup/SD pulse delivery after storage. More expensive than commodity cells. |

Availability/price examples checked November 26 (listings are not our capacity
tests or guarantees of stock/shipping):

- 21700: [Taiwan momo Samsung 50E listing](https://www.momoshop.com.tw/TP/TP0000178/goodsDetail/TP00001780000437)
  advertises 5,000 mAh at NT$198. [Thai GLINK 21700-5000](https://www.glink.in.th/แบตลิเธียม-รุ่น-21700-5000/)
  advertises 5,000 mAh / 18.5 Wh, a protection board and ฿120 including VAT.
  These illustrate local sourcing and quoted prices, not verified supplier
  quality. For a manufacturer reference, [Molicel P50B](https://www.molicel.com/inr-21700-p50b/)
  is a 5 Ah 21700 cell; choose the actual cell by its own specifications.
- ER34615H: [RS Thailand's Ansmann listing](https://th.rs-online.com/web/p/speciality-size-batteries/0152272)
  quotes ฿972.71 excluding VAT / ฿1,040.80 including VAT, with overseas-warehouse
  stock. [Taiwan 100Y also lists an ER34615](https://www.100y.com.tw/product/51868);
  its live price/stock were not confirmed. The [Ansmann manufacturer's datasheet](https://docs.rs-online.com/5372/A700000011972529.pdf)
  specifies 3.6 V, 19 Ah at 1 mA to a 2 V endpoint, and 103 ± 4 g. Nominal
  energy is approximately 68.4 Wh. That is a different test condition from
  Rainus's pulsed load; verify usable energy and voltage through discharge.
- Lithium-thionyl chloride cells can develop passivation during storage;
  pulse response needs testing rather than assuming the Ah rating alone
  guarantees an SD write. [Saft's LS33600 specification](https://saft4u.saft.com/en/download_file/14c240ea-9799-4cf6-ba96-f7ec4b99c0ad/English)
  discusses optional pulse-support capacitors. Add a reservoir only if the
  selected cell/converter waveform requires it.

Two 5 Ah 21700 cells give a modeled 923–948 days (about 2.5–2.6 years) at
N=256 using the same 90% efficiency / 80% usable-energy assumptions. This is
an energy-budget comparison, not a measured pack rundown. Rechargeable
LiFePO4 is another locally sold option, but a 3.2 V / 6 Ah cell stores only
19.2 Wh, similar to one 5 Ah 21700: the larger Ah number alone is not a major
capacity upgrade. [Thai RKB example](https://www.rkbbattery.com/product/32700-6000mah-lifepo4-rechargeable-lithium-iron-phosphate-battery/).

All these raw cells require an external power path to provide the requested
**regulated 5 V** at `5V_USB` and GND. A single lithium cell/parallel pack uses
a boost converter. A buck-boost converter is appropriate for a common
three/four-D-cell design that spans both sides of 5 V; four fresh alkaline D
cells must not be assumed safe to feed directly into a pin labeled 5 V.
Use a protected pack for rechargeable cells; no dev-board modification is
required for an external regulator connected to the header.

Select and measure the converter at the actual **approximately 1.17 mW load**,
including idle draw and the SD bursts. A high-current efficiency headline is
not a measurement at this operating point. A 1 mA draw at a 3.7 V battery
would consume 3.7 mW before powering Rainus, dominating the logger's budget.
Ordinary phone power banks are not a reliable default for this load: minimum
load shutoff and timed low-current modes can stop the logger. [Anker's own
documentation](https://service.anker.com/uk/article-description/How-to-activate-trickle-charging-mode-for-Anker-PowerCore-Essential-20000)
states that this model's trickle mode ends after two hours. A prebuilt 5 V
pack qualifies only if continuous low-load operation and its own power draw
are verified.

## Storage versus buffering

The firmware batches LOG_BUFFER_LENGTH event timestamps in RAM (default 10),
while an interrupt-driven queue holds up to 31 input events, including manual
flush requests, during an SD write. Between successful commits, a power loss
can lose up to LOG_BUFFER_LENGTH minus one buffered events. During a write, it
can lose the current batch or corrupt earlier FAT data as well. An unfinished
batch remains in RAM during a dry period until a PA2 manual flush or further
tips fill it. PA2 writes the partial batch plus a timestamped collection
marker, syncs once and acknowledges with two brief flashes when LEDs are
enabled; logging then continues. Even an empty batch writes a marker.
Low-battery
handling is not implemented. A queue overflow stops the logger
with an error (visible only when LED flashes are enabled), but may already have
lost events. Test capture under real write delays and realistic bounce before
relying on it.

The firmware opens the log in append mode during startup and retains its
FatFs file object across STOP sleep, syncing each batch. This avoids repeated
directory lookup and traversal of the cluster chain to the end. The initial
open or creation can still be slow, and other card/allocation delays remain.
Compare startup and data batches on large files and crowded directories using
the PPK2; host sector-read tests do not measure card energy. Measure automatic
batches at the chosen setting on the intended card/power path. The November 26
results above now compare 2–256; repeat steady-state runs to characterize the
variation instead of treating a single result as a guaranteed charge cost.
See the README for the experiment procedure. FRAM or another nonvolatile store
remains an option if a smaller loss window becomes important.

## Oil and water

An intact reed switch's contacts are hermetically sealed; a nonmagnetic oil
outside the glass should not stop magnetic actuation by itself. The rest of the
gauge, wiring, joint, switches, plastics, adhesives, battery, SD socket and
seals still need compatibility and long-duration tests with the exact oil.
Immersion oil can migrate into connectors and sealed components; it does not
make an enclosure watertight, and water that enters can still collect at low
points. Keep the gauge's moving bucket and measurement path out of the oil and
use a sealed, strain-relieved cable entry. Do not assume a battery is approved
for immersion. Compare an oil-filled prototype with a sealed, dry, desiccated
enclosure in a humid/wet soak test, inspecting seals, water ingress, current,
event counts, and retrieval/serviceability. Check both site rules and any
environmental consequences before using oil in a cave.

[Cave Pearl's field notes](https://thecavepearlproject.org/2023/03/17/waterproofing-your-electronics-project/)
are especially relevant: their team reports using mineral-oil immersion for
some logger designs, but avoids parts with paper elements or vent openings;
they also describe water vapor permeation and water wicking along cable strands.
We do not know if these particular batteries, card sockets, adhesives, or oil
are rated for long-term immersion. In a concrete example, [Nippon Chemi-Con](https://www.chemi-con.co.jp/en/news/detail.php?id=release20241101)
reports that conventional aluminum electrolytic capacitor seals can degrade in
immersion. Do not infer from this that the nano board necessarily uses that
capacitor type: identify the actual parts first.

### Battery-powered mineral-oil trial — started December 1, 2026

At **00:06 PST / 08:06 UTC**, the user started Rainus and Testus with a clean
Eastbull 4 GB card, three series-connected Duracell D cells measuring **4.39 V**,
and both boards plus the cells submerged in Walgreens laxative mineral oil.
The cells came from a couple of packs; their product line and prior use were
not specified. Pack power goes directly into Testus's 5V/GND headers, then
from its other 5V/GND headers to Rainus. No converter was described. Exact oil
product, container/closure, individual cell voltages and loaded/unloaded voltage
measurement conditions were not supplied.

Both default deployment scripts were used. Rainus therefore requests low-power
STOP with normal RAM voltage and batches **ten**, not 32, events. Testus's
checked defaults generate 5,760 tips and six A2 markers, nominally finishing
around **08:06:20 PST** that morning, subject to startup offset and clock drift.
With an initially clean file and no resets/extra inputs, expect **5,767 CSV
lines including the header**. See the [devlog](../devlog.md) for the detailed
start record and timing expectations.

At **18:35 PST on December 1** (18 h 29 min after the start), the user reported
**4.33–4.34 V after two Testus rounds**: a 50–60 mV change from the initial
4.39 V. The user subsequently clarified that voltage was measured with the
pack **still connected to both boards**, whereas earlier practice measured the
pack disconnected. The initial reading was not explicitly labelled as loaded.
Loaded voltage is useful, but the 50–60 mV change is not a load-matched capacity
or service-life measurement. Testus draw and the second-round restart method
remain unspecified; compare future voltages under the same load conditions.

The supplied SD file was audited and preserved at
`experiments/2026-12-battery-oil/rainlog_2026-12-01_a7f9cb10.txt`. Its first
11,533 lines contain **two complete runs of exactly 5,760 tips and six markers
each**, with no malformed rows or timestamp reversals inside either run.
Tip intervals are overwhelmingly five seconds (only four/six-second exceptions).
This supports successful count/cadence operation in the battery/oil setup.

The entire file has 11,592 lines: 11,572 tips, 19 markers and one header.
The excess is two later tip/marker pairs and a subsequent 50-tip partial run
with five startup markers. At that partial run, RTC time rolls back to the
initial build-time range. The user reported that handling may have interrupted
power to one or both boards, consistent with that later restart. Treat this
portion separately from the two complete successful runs. The precise cause
was not instrumented; post-immersion inspection has not been reported.

This trial combines battery supply, oil exposure and two
powered boards; it is not an isolated Rainus current/runtime measurement.
Testus continues drawing power after its event sequence ends. Successful
completion would establish this trial's functional result, not long-term
material compatibility, waterproofing, or a guaranteed battery service life.

One candidate for no-board-modification trials is a dry sealed inner enclosure,
assembled in low humidity with fresh indicating desiccant, inside a larger
drip shield; put a strain-relieved cable through a designed sealed gland or
encapsulated wire break. Clean and dry the boards, then selectively coat only
compatible areas, keeping the SD and USB contacts clean. Compare like-for-like
units with and without the cable penetration and coating, and log internal RH
and temperature over wet/dry and temperature cycles. A dry dye or moisture
indicator can help distinguish bulk water entry from vapor exposure. Reserve
space for desiccant, battery, and a cable bend; never use an oven or wet testing
on an energized lithium battery without a purpose-designed procedure.

## Seattle outdoor rain-gauge trial — log reviewed December 1, 2026

Separately from the D-cell/oil trial, the user ran an actual rain gauge outside
their Seattle home. Rainus and one 18650 were under a bucket, with the rain
gauge on top. The cell supplied the **5V/GND headers directly**. The user
reported a loose Dupont power lead slipping off its pin; this was the observed
termination, not measured cell depletion. Exact deployment/interruption times,
battery capacity/protection/voltages and SD card model were not supplied.

The archived log is
`experiments/2026-11-seattle-outdoor/rainlog_received_2026-12-01_716445c4.txt`.
It contains **230 valid sensor records, one header and no collection markers**,
all from chip `CDAB207B0FBCFCE239E339E3`, build `1795571545`. Recorded events
run from **Nov. 24, 17:53:00 to Nov. 30, 12:41:16 PST** (5 d 18 h 48 min 16 s).
Times strictly increase; the minimum saved interval is 27 seconds, with no
rapid repeat clusters. The first record is 35 seconds after build time and
may be a bench input, so the timestamp span is not a measured outdoor runtime.
The build predates the latest low-power default; its exact sleep settings
cannot be verified from the CSV.

The count fits 23 ten-event batches. A count divisible by ten does not prove
1–9 lost events: a disconnect between completed writes could leave **0–9**
buffered tips, with no way to determine the number from this file. In-progress
write loss can differ. There is no independent rain-tip count or per-tip depth
calibration in the report. This trial adds useful natural-input evidence and
identifies power-connector retention as a field issue; it does not establish
battery capacity, remaining service life or cave moisture resistance.

## Planned paired-gauge December trial — December 6, 2026

The user plans to run two default Rainus builds from one three-D-cell series
pack, without Testus, outdoors in Seattle. One uses the large calibrated
reference gauge from earlier deployments; the other uses an inexpensive small
gauge. The mineral-oil setup remains sheltered under a bucket. Initial loaded
and unloaded pack voltages and the actual start time will be reported later.
Default firmware is low-power STOP, normal RAM voltage and ten-event batches.

Before interpreting results, record each gauge's board chip ID, the reference
mm/tip, separate log/card identities, and actual wall-clock times of A2 start
and end markers. Flush both while powered at collection so uncommitted tails
do not bias the ratio. The calibration estimate over matched rainfall is
`mm_per_small_tip = mm_per_reference_tip * reference_tips / small_tips`;
check consistency between storms rather than assuming a universal factor.

Voltage checkpoints track supply behavior; actual charge used needs current
integration or an explicitly estimated power budget. This pack supplies two
Rainus boards, so it measures their combined load. Take initial unloaded
voltage before beginning, then avoid power interruptions for later readings.
The prior handling reset/RTC rollback and loose outdoor power lead are concrete
reasons to preserve/secure power and record any interruptions.

This is an outdoor immersion/endurance comparison, with direct water entry
intentionally excluded. Exact oil product, immersed components, D-cell/card
models and inspection conditions were not restated. The start/readings and
outcome are pending; see the December 6 devlog entry for the proposed protocol
and the distinction between gauge calibration and historical logger accuracy.

### Deployment baseline — December 6, 2026, 23:35 PST

The user reports the planned pair was flashed at **22:56 PST** and placed
outside at approximately **23:35 PST** on December 6 (December 7 **06:56 UTC**
and **07:35 UTC**, respectively). Two default Rainus loggers share the
three-series-D-cell pack, without Testus. Default automatic batching remains
**ten events**, with low-power STOP and normal RAM voltage.

| Measurement / condition | Deployment report |
| --- | --- |
| Pack disconnected | **4.33 V** |
| Pack connected to both Rainuses | **4.33 V** |
| Manual-save check | A2-to-GND produced blue flashes before deployment; card contents not reviewed yet |
| Housing | Emptied/cut Mane & Tail shampoo bottle; top partially heat-fused back on with many holes remaining |
| Exposure | Under a bucket in front of the user's Seattle house |
| Gauges | Large bucket sensor similar to [HOBO S-RGE-M002](https://www.hobodataloggers.com/products/sensors/s-rge-m002); small grey sensor similar to [DFRobot product 2689](https://www.dfrobot.com/product-2689.html) |
| Oil | Planned immersion; actual fill/product/immersed parts not explicitly confirmed in this checkpoint |

There is no resolved loaded/unloaded voltage difference in the reported
readings. These are voltage baselines, not a capacity or current measurement;
SD-write transients were not characterized here. Current cell/card details
and the actual harness arrangement were not restated. Board chip IDs will be
mapped to the physical gauges after retrieval; the linked products do not
establish either installed mm/tip calibration.

Use the approximate **23:35 PST wall-clock start** when reviewing the eventual
logs. RTC time can restart at build time after a power interruption, so the
reported flash time and successful A2 LED check do not establish exact clock
alignment. The perforated bottle relies on the bucket for shelter and is not
a sealed enclosure. See the "Paired-gauge Seattle deployment started" entry
in `../devlog.md` for the complete initial record.
