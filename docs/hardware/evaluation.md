# Rainus hardware evaluation

First pass, 2026-12-26. [Field requirements and access profiles](README.md).
The costs below are screening estimates. No design has passed the field tests.
No PCB, SKU or firmware change is implied.

**Test the clock and storage first.** A small average current is useful only
if the clock stays accurate and the memory survives interruptions. Even with
a free MCU, the flash, termination and enclosure can consume most of the budget.

## Which processor earns its place?

Use one workload for dev boards and custom boards. Log two contacts, preserve
time and recover records. Measure idle current after setting up the real wake
sources and storage. Then measure charge per tip and during a download.

| Candidate | What to learn | Main question |
| --- | --- | --- |
| Existing [nanoCH32V203](../../ch32v203/POWER_AND_ENCLOSURE.md) with microSD | Known firmware and measured reference | Can switching storage off beat the startup cost and still bound data loss? |
| [ESP32-C3](https://documentation.espressif.com/esp32-c3_datasheet_en.pdf) module | Familiar tools, BLE, roughly 5 µA deep sleep vs 130 µA light sleep under datasheet conditions | Can deep sleep retain enough state and return to capture fast enough? Measure the full wake path. USB Serial/JTAG limits the choice of USB interface. |
| [STM32U083CC](https://www.st.com/en/microcontrollers-microprocessors/stm32u083cc.html) wired, with optional BLE module | Native USB and [Stop 2 with retained SRAM and RTC](https://www.st.com/resource/en/datasheet/stm32u083cc.pdf) | What is the price of an optional second processor, including power switching, programming and fault recovery? |
| [nRF52840](https://www.nordicsemi.com/Products/nRF52840) module, e.g. [Raytac MDBT50Q-1MV2](https://sc-c.digikeyassets.com/en/product-highlight/r/raytac/mdbt50q-1mv2-module) | BLE, USB and QSPI flash on one controller | Does the complete module cost less than the wired controller plus radio? Disabling BLE saves energy but leaves the module cost. |

### Two builds to cost first

- **Wired.** Two AAs feed a regulated rail for STM32U083CC, a qualified time
  reference and external memory. Protected switch inputs wake the MCU. Internal
  USB handles downloads. Evaluate a switched BLE module footprint on the same
  board. A fully disconnected radio needs an independent wake source before
  a phone can discover it.
- **Wireless.** Substitute a module with nRF52840 and integrated antenna for
  both processors. Keep the same clock, memory, connector, USB service protocol
  and enclosure where feasible. Place the antenna clear of cells and wiring.
  Test range after sealing. Start with five-second connectable advertising or
  a reed-activated window. Keep logging during connection and disconnects.

A common PCB is useful when the assembly variants omit parts. First compare
identical radio hardware with different profiles against an optional radio.
Only route alternative controller footprints if the savings justify the board
area and two firmware targets. Share the test fixture, mounting holes, storage
format and protocol even if the PCBs differ. At 50 units a $2 saving buys
$100 of extra engineering, fixtures and inventory.

Secondary candidates for screening are ESP32-H2, nRF54L, EFR32, TI CC23xx,
DA145xx, WCH CH58x and Telink for wireless, plus STM32U5, MSP430FR and AVR/PIC
for wired logging. Check available modules, documented sleep behavior, toolchain,
debugger, flash interface, native USB and supplier stock before a full design.
A cheaper MCU that requires another interface chip or a custom workshop tool
can increase the assembled cost.

## Clock accuracy is a hard constraint

A 365-day year has 31,536,000 seconds. One part per million (ppm) means
31.536 seconds per year. The maximum average frequency error for 60 seconds
is **1.9026 ppm**. Even 2 ppm permits 63.072 seconds. Resolution is separate.
A precise calendar clock with a seconds-only readout still needs a subsecond
counter and a way to align its phase with the event timestamp.

| Example | Specified range | Annual error at that bound | Decision |
| --- | --- | --- | --- |
| [Analog Devices DS3231](https://www.analog.com/en/products/DS3231.html) | ±2 ppm from 0 to 40 °C, ±3.5 ppm over −40 to 85 °C | 63.1 or 110.4 s | Neither bound assures the field requirement. |
| [Micro Crystal RV-3032-C7](https://www.microcrystal.com/fileadmin/Media/Products/RTC/Datasheet/RV-3032-C7.pdf) | ±2.5 ppm over −40 to 85 °C | 78.8 s | Attractive 160 nA at 3 V. The broad rating alone is insufficient. |
| [SiTime SiT7910](https://www.sitime.com/products/oscillators/specialty-oscillators/aero-defense/sit7910) | 32.768 kHz oscillator with grades up to ±0.4 ppm over temperature | 12.6 s at 0.4 ppm | Precision benchmark. Needs a compatible counter. Check total tolerance, aging, power, price and availability before shortlisting. |

These are frequency contributions only. Budget initial tolerance, temperature,
supply effects, assembly shift and aging without double counting included terms.
Record UTC setting uncertainty independently. Demand a documented error budget
over both years. A good sample at room temperature cannot qualify production.

Test multiple assembled boards with a traceable time reference at −10, 0, 20,
40 and 50 °C and across temperature transitions. Log the time difference at
the start and end of each stable dwell. Divide the change by the elapsed
reference time and multiply by one million for ppm. At the limit, a 24-hour
dwell permits just 164 ms drift. Use a clock output or hardware-captured
reference pulses with uncertainty well below this. Repeat at low cell voltage.
Do not count technician visits or retrospective fitting as a pass.

## Capacity and durability

Budget 731 days for a deployment crossing a leap day. One transition every
five seconds gives **12,631,680 records**. Four bytes each requires
50,526,720 bytes. A 512 Mbit device holds 67,108,864 bytes (64 MiB), leaving
16,582,144 bytes before overhead. An eight-byte layout needs 101,053,440
bytes, too large for this part. Never budget from the average compressed size
unless there is a strict upper bound.

A candidate format packs a 30-bit elapsed count in 100 ms units plus one bit
each for state and channel. The counter spans roughly 3.4 years. Use typed
blocks for diagnostics and time changes. For example, a 256-byte block with
16 bytes of overhead and 60 events needs 53,895,168 bytes for the full event
load. One 16-byte diagnostic per hour adds 280,704 bytes before framing.
Account for unused space at partial boundaries, journal, fault reserve,
integrity checks and interrupted writes. Do not close a mostly empty block
for each diagnostic without recalculating capacity.

| Storage path | Why test it | What would rule it out |
| --- | --- | --- |
| Serial NOR with pre-erased space | Compact append-only log, predictable addressing | Excessive program charge, partial-page restrictions or earlier records corrupted by a torn write |
| Small FRAM journal plus larger flash | Persist tips before collecting a full page, then replay after reboot | Extra BOM or a failure between page commit and journal retirement that loses or duplicates a tip |
| EEPROM journal | Alternative if cheaper | Write latency or endurance at the hottest metadata address |
| Switched microSD | Broad availability and easy bench reading | Back-power through I/O, mount costs, opaque write caching or filesystem damage |
| Raw NAND | Higher capacity if NOR is too expensive | ECC, bad-block management and recovery costs outweigh density savings |

**Acceptance test.** Drive a known sequence from [Testus](../../ch32v203/testus/README.md)
or a pulse generator. Compare raw edges and accepted records separately.
Randomly cut power around event capture, page boundaries, journal retirement,
synchronization and startup. Repeat at low voltage, with the log nearly full
and during downloads. Check for at most one missing accepted event, no changes
to older records and no duplicate replay. Include paired simultaneous edges.
A checksum detects a torn write but cannot restore lost events. A RAM-only
batch of 60 would expose up to 59 waiting records before programming starts.

## Energy budget

Two series cells add voltage and retain the capacity of one cell in mAh.
For a screening assumption of 2,900 mAh and a 30% reserve over 17,544 hours,
the ceiling is about **116 µA at the pack**. A 20 µA average uses 351 mAh.
The [Energizer E91 curve](https://data.energizer.com/pdfs/E91NA0426.pdf)
uses a 0.8 V cutoff per cell at 21 °C. A rail requiring 2.7 V from two cells
directly may lose useful capacity early. Compare converters by measured pack
energy over the discharge curve, including low-load losses and write bursts.

Measure quiet current and charge above that baseline. With charge in µC and
event rate in Hz, their product is added average current in µA. At one tip
per five seconds, each 50 µC of incremental capture and storage costs 10 µA.
A 3 V pull-up through 10 kΩ costs 300 µA while held closed. Test shorted and
wet cables as well as open switches. Changing the pull-up changes noise and
leakage tolerance. Check both on actual coiled leads.

- Existing board measurements were about 73 µA in a no-card diagnostic and
  173 µA with the Eastbull card in a working logger. Those test configurations
  differ. Keep the supply voltage and enabled functions beside every result.
- [Panasonic's BLE example, slides 37–39](https://www.rutronik.com/fileadmin/rutronik/Exhibitions/2021/Embedded_World_2021/Downloads/Pr%C3%A4sentation_Panasonic.pdf#page=39)
  implies about 10.5 µC per advertisement at 3 V. Assuming similar event
  charge, every five seconds adds 2.1 µA at that rail. At an assumed 10 mA,
  two minutes of downloads per month adds 4 mAh per year. Verify with actual
  phones. A two-minute visit at 500 kbit/s payload carries 7.5 MB. A full
  50.5 MB history would take about 13.5 minutes at that rate.
- Prioritize common AA alkaline cells. Compare lithium AA, low-self-discharge
  rechargeable AA and specialist primary cells for availability, temperature,
  peaks and replacement logistics. Keep coin cells as a research variant.
  A [225 mAh CR2032](https://industrial.panasonic.com/cdbs/www-data/pdf2/AAA4000/AAA4000C496.pdf)
  has only about 9 µA with the same reserve, before checking transient sag.

## Packaging and field validation

Test the complete cable path. A gland seals the jacket. Water may still enter
a damaged cable and travel between strands. Measure each insulated conductor
and the outer jacket before picking seals. A coiled cable counts in full.

- [Amphenol AT04-2P-KIT01](https://www.amphenol-sine.com/at04-2p-kit01-2-way-pin-receptacle-wedge-and-contacts-kit_p_5775.html)
  and [AT06-2S-KIT01](https://www.amphenol-sine.com/at06-2s-kit01-2-socket-plug-wedge-and-contacts-kit_p_5769.html)
  list 1 m for 24 h when mated. Individual insulation must fit 2.24–3.68 mm.
  These are for a single passive switch. Price three positions for A, B and
  return. Check low-current contact performance as well as mechanical fit.
- [Bulgin 400](https://www.bulgin.com/us/products/pub/media/bulgin/data/400_power.pdf)
  is a threaded alternative tested at 10 m for two weeks. Include contacts,
  both halves and unmated caps in a quote. A mated rating does not establish
  that a connector can be joined underwater.
- Start with a serviceable polymer enclosure and replaceable gasket. Compare
  dry and oil-filled samples with the same wiring and thermal cycles. Record
  humidity where measurable, mass, leakage current, clock drift, connector
  resistance, false events and radio range before and after immersion.
  Inspect battery terminals and seal compatibility. Test the assembled unit
  again after service. Corrosion alone does not isolate the failure path.

## Cost screen at 1, 10, 50 and 100 units

USD per device, reference prices seen 2026-12-26. **Partial BOM only.**
Use the largest published break at or below the requested quantity. These
catalog snapshots are not a stock guarantee. In particular the RTC listing
had no stock and the ST listing showed only two. The RTC is a comparison
part with insufficient guaranteed accuracy. Do not release this list to buy.

| Component, one each | 1 | 10 | 50 | 100 |
| --- | ---: | ---: | ---: | ---: |
| [W25Q512JVFIQ NOR](https://www.lcsc.com/product-detail/nor-flash_winbond-w25q512jvfiq_C2962011.html) | 12.1118 | 10.5520 | 8.9428 | 8.1448 |
| [RV-3032-C7 comparison RTC](https://www.lcsc.com/product-image/C5127802.html) | 3.4306 | 2.9231 | 2.6046 | 2.2794 |
| [STM32U083CCT6 wired MCU](https://www.lcsc.com/product-image/C29759434.html) | 5.2325 | 4.4902 | 4.0484 | 4.0484 |
| Wired subtotal, three parts | 20.77 | 17.97 | 15.60 | 14.47 |
| Wireless subtotal, replacing the MCU with a flat $6.50 module assumption | 22.04 | 19.98 | 18.05 | 16.92 |

The wireless estimate holds the Raytac module reference price linked above
constant to expose sensitivity. It is not a volume quote. At 50 units the
wireless estimate leaves **$6.95** of a $25 target. A [three-way DTM kit](https://www.ksvlooms.com/products/3-way-mated-deutsch-dtm-connector-kit-dtm04-3p-and-dtm06-3s-nickel-24-20-awg)
listed at $6.28 retail would nearly exhaust that alone. Its [published immersion
conditions](https://www.te.com/en/products/connectors/automotive-connectors/intersection/deutsch-dtm-connectors.html)
do not establish a 24-hour pass. Compare lower-cost storage and termination
before spending much effort shaving cents from the MCU.

For each assembly variant, quote regulator and passives, protection, journal,
reed, USB, PCB, assembly setup divided by batch size, assembly per unit, cells,
holder, enclosure, gasket, gland, cable, both connector halves and test time.
Record manufacturer number, quantity per unit, stock, minimum order, currency
and quote date. Divide total batch cost by the number of working loggers.
Show one-time tools and logistics separately. Approve a build only after
the clock, storage integrity, connector fit and complete cost are reconciled.
