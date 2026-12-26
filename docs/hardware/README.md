# Rainus field logger design brief

Agreed requirements, 2026-12-26. Hardware selection remains open.
See the [hardware evaluation](evaluation.md) for calculations and experiments.
The [CH32V203 prototype](../../ch32v203/README.md) and original ESP32-C3 build
are useful baselines. Neither has been qualified against this brief.

## What the field team needs

A technician can leave a sealed logger connected to a tipping bucket for two
years, then recover the time of every tip without a network, a particular cloud
service or the original developer. The same logger should accept other passive
switches. It must keep recording while someone downloads observations.

Prefer locally obtainable AA cells and ordinary phones and computers. Compare
complete units at 50 pieces, targeting US$15–25 each. Include storage, battery,
PCB assembly, enclosure, sealing, cable and both sides of the connection.
Exclude the instrument itself. Show tools, engineering, postage, taxes and
spares separately. Evaluate pricier variants where measurable benefits justify
them. Favor the cheaper equally reliable design for fleet deployment.

## What a deployment must survive

| Requirement | Acceptance criterion |
| --- | --- |
| Unattended operation | Two years without a visit, clock correction or battery swap. Evaluate two AAs first. Below 20 µA average is a stretch goal at the battery terminals. |
| Time | At most 60 seconds of uncorrected drift per year across −10 to +50 °C. Record initial UTC setting error separately. No credit for phone visits or corrections during analysis. |
| Exposure | Condensing humidity, outdoor rain and temperature cycles. Test a complete assembled unit with its mated connector at 1 m freshwater depth for 24 h. |
| Service | Workshop-reopenable enclosure, roughly 90 × 65 × 30 mm or smaller. No routine opening in the cave. The wired variant travels back as a whole unit. |
| Capacity | At least 12.6 million transitions across both channels, including a sustained event every five seconds for two years. Size for the actual calendar interval and overhead. |
| Capture | Timestamp resolution of 100 ms or finer. Accept legitimate events 100 ms apart and independent simultaneous inputs. Verify switch bounce and minimum pulse width with real sensors. |
| Failure | At abrupt power loss, lose at most one event already received and preserve all earlier committed data. Test simultaneous inputs, including during writes. Power-off time itself is a gap in coverage. |
| Full storage | Stop accepting new observations. Preserve old records, signal FULL and keep retrieval working. Reserve space for final status and faults. Never wrap silently. |

### Inputs

Provide two independent, unpowered dry-contact channels. Each selects disabled,
closing, opening, both edges or a service marker with manual flush. Rain gauges
default to closing only. A held switch produces one closure. Track debounce per
channel with finer timing than the exported timestamp. A service marker is never
a tip. Do not use the second sensor input as the only way to activate BLE.

Use a short jacketed pigtail through a gland with a replaceable sealed end.
A single switch needs two conductors. Two switches can use three with a shared
return when the instruments permit. Support 6 m total cable including coils,
and test 10 m. Keep optional powered sensors separate. Leave unpopulated bus,
analog and switched-power pads only if they do not drive cost, leakage or PCB
size. Long-distance powered sensors and an integrated, penetration-free bucket
are separate future variants.

## Access and field workflow

Configure **radio availability**, **connection permissions** and **magnet
behavior** independently. A magnet signals presence. Anyone with a magnet can
trigger it. Do not treat a magnet as proof of a technician's identity.

The following are proposed presets. The field default keeps erasure on USB.
Check permissions on the logger for each operation, regardless of the client.

| Profile | Ordinary BLE | Magnet during BLE | Internal workshop USB |
| --- | --- | --- | --- |
| Simple field | Discover, identify, read and resume downloads | Ignored, including for wake and privilege changes | Read, set UTC, start deployment, configure, update and explicitly erase |
| Field with sync | Same read access | Temporarily permit UTC sync and starting a new deployment without erasing history | Same workshop operations |
| Radio quiet | Off | Optional temporary read window, or completely disabled | Same workshop operations |
| Local test | Explicit allowlist can include mutating operations, including erase | Configurable, including disabled | Provision or restore profiles |
| Wired only | Unavailable | No BLE | Same workshop operations |

Suggested safeguards for testing are a conspicuous test indicator, explicit
selection of the device ID before erase and an automatic return to a field
profile before deployment. A public command must never grant itself additional
permissions. Reject disallowed requests even if sent directly without the app.
Scope temporary access to one connection and expire it on disconnect or timeout.
A held magnet must not renew access indefinitely.

1. **Prepare.** Check identity, storage, clock and battery. Verify an actual
   closure on each used channel. Fit fresh cells and record the instrument ID.
2. **Set time.** For sealed initialization, provision a one-time sync window
   over USB before closing. After sealing, connect, establish UTC, read it back
   and enter the chosen field profile. In simple field mode, the magnet is now
   ignored. When no radio is allowed, set UTC on USB before closing and keep
   battery power uninterrupted. A wired-only unit cannot sync through the seal.
3. **Collect.** Identify the device, request records after the last verified
   sequence number, check integrity and save locally. Aim for under two minutes
   on a routine incremental visit. The reader keeps its own download position.
   Ordinary retrieval neither clears observations nor changes the clock.
4. **Return.** If full, damaged or low on power, exchange the complete logger.
   At the bench, verify the archive before explicitly erasing or changing cells.
   Test the seal again after workshop service.

### Time and data contracts

- Maintain monotonic ticks within each session. Store UTC synchronization points
  with the corresponding tick count, session ID and setting uncertainty. Keep
  firmware build time as provenance only. Never restore it as plausible UTC.
- A separate backup battery is optional. If UTC becomes unreliable, append one
  clock-loss marker. Interpret subsequent ticks as relative until a new trusted
  synchronization. After abrupt loss, write the marker at the next boot if
  necessary. Start a distinct session if the counter reset. Never invent the
  duration of an unpowered gap. Repeat validity in block headers so partial
  downloads are intelligible. Preserve raw records across every synchronization.
- Separate event records from session headers, clock changes, service markers,
  battery measurements, reset causes, faults and storage status. Internal
  humidity is especially useful in test units. Keep record order when two
  timestamps match. Export CSV without requiring CSV on the device.
- Publish a versioned protocol with a documentation URL, readable offline
  instructions and example decoders. Expose identity, format, status and help
  over USB and, where fitted, BLE. Document byte order, units, channel mapping,
  checksums, paging, errors and resume behavior. A generic BLE explorer must be
  able to find the help text. Target an offline Android client and a Python CLI.
  A dedicated reader can be optional.
- Provide internal USB for workshop service and separate debug pads for first
  flash and recovery. Reusable bench probes are acceptable. Routine field work
  must not depend on one.
