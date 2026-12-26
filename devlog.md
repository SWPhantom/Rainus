2022-09-16 15 48
GK and I both have our Arduino IDEs writing to the TTGO DOI Plus

Trying to get the SD card writer/reader to work. Using PulseView to debug which pins are used for the SPI protocol.

References:
SD Card
https://randomnerdtutorials.com/esp32-microsd-card-arduino/
https://github.com/Xinyuan-LilyGO/LilyGo-T-OI-PLUS/blob/main/schematic/T-OI_PLUS_Schematic.pdf
https://itp.nyu.edu/physcomp/labs/labs-serial-communication/lab-data-logging-with-an-sd-card-reader-using-spi-communication/
https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-reference/peripherals/spi_master.html

ESP32C3/TTGO T-IO
https://github.com/Xinyuan-LilyGO/LilyGo-T-OI-PLUS
https://github.com/Xinyuan-LilyGO/LilyGo-T-OI-PLUS/blob/main/schematic/T-OI_PLUS_Schematic.pdf
https://www.studiopieters.nl/esp32-c3-pinout/

I2C/RTC
https://create.arduino.cc/projecthub/electropeak/interfacing-ds1307-rtc-module-with-arduino-make-a-reminder-08cb61

Deep Sleep
https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/sleep_modes.html



GK:
Getting the board to be flashed was problematic.
Did NOT install drivers.

Added gk to the dialout group in Linux. 
Added read/write perms to ttyusb0.
  Noticed that the first time the device was plugged in, it routed to ttyusb0. BUT second time it was connected, it was routed to ttyacm0 device.
Added read/write perms to ttyacm0 as well.

Confusing part was the extra remapping to acm0


2022-09-17 00 42
Much blood was spilt

SD card is read and written to.
I did REALLY well. I DESERVE a shake. Denny's??
It IS open right now.

Lessons learned:
File names need leading slashes. Files need to be closed to be saved.
GK adapted some example code into other code.
vspd->fspd in one example, then use the spi init code in an SD example code.

We had issues with pins.
2, 4, 5, 6 for MISO, MOSI, CLK, SS respectively seemed to work.
Plugged the board into breadboard, to break out into the SD reader and the logic analyzer was a good move. Analyzer claws are neat, but finicky.

We took a walk. It helped (maybe).


Checkpoint: Can write files to SD card now.
Next, need to get the other SD card reader working (MAYBE)
REALLY next, need to work on the RTC integration.

Then, button press to get out of sleep, do the reading and writing, and done.


2022-09-17 11 21
Waking up.

Light day today- looking at RTC usage, then temp/humidity sensor, to finish implementation tomorrow.

Woe is us!
Writing to the file in the loop results in an empty file.

Reverting to only writing to the file in the setup function works.

Found the issue- we were opening the file even after we were done. No corruption, but the file was blanked.

Solution: FILE_APPEND
    txtFile = SD.open(filename, FILE_APPEND);

vs
    txtFile = SD.open(filename, FILE_WRITE);

as per
https://forum.arduino.cc/t/appending-datas-to-file-instead-of-recreating-the-file-w-sd-h-library/467651/9


2022-09-18 13 07
Got the I2C RTC working using 
https://create.arduino.cc/projecthub/electropeak/interfacing-ds1307-rtc-module-with-arduino-make-a-reminder-08cb61
Had to initialize the RTC and start its running with
  rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));


2022-09-19 00 13
Checkpoint message. Refactored code to be neat.
We now log the times cleanly, along with the ID of the chip.

2022-09-19 00 44
Starting to add button functionality.

2022-09-19 01 09
Finished button functionality.
Next up, deep sleep!

Temp/Humidity later.
Ordered other RTCs, also



2022-09-19 14 28
Starting deep sleep work
Thinking about too many clicks too fast, of using an exponential backoff, etc

16 18
Done with deep sleep
Added todos. Added debug printing switch.
Did a few 4 17 button presess
1x 4 18
2x 4 21
1x 4 22
3x 4 27 (see 6)
4x 5 37 (see 8, with 2 clicks at 5 36)
6x 5 58 (see 11)
reset at 5 58
3x 5 58 (SEE 4 (could be... 3)

Will come back later to do more


TODO:
* Hook up battery to terminals, see if we get ok 5v power. If so, no need to stress over RTCs
* String concatenation instead of 12 prints to file.
* Cases for different part removal in the field (battery, SD card, etc)
* remap pins for optimal placement of SD card, RTC
* Ideate on case/fixturing
** temperature/humidity


2022-09-19 18 03
Tested the program over time. Need to add logic where the logger:
Wakes up on rain gauge button press, logs data, waits until the button is NOT pressed again, THEN goes to sleep.

Another test, after debounce logic:
3x 6 16
5x 6 17
hold @ 6 33
12x 6 34

Worked!
Holding worked well, all data looks a-ok:
```
7598744,2022-09-19T18:16:45,1663611405,716926605
7598744,2022-09-19T18:16:46,1663611406,716926606
7598744,2022-09-19T18:16:46,1663611406,716926606
7598744,2022-09-19T18:17:06,1663611426,716926626
7598744,2022-09-19T18:17:06,1663611426,716926626
7598744,2022-09-19T18:17:06,1663611426,716926626
7598744,2022-09-19T18:17:06,1663611426,716926626
7598744,2022-09-19T18:17:07,1663611427,716926627
7598744,2022-09-19T18:33:48,1663612428,716927628
7598744,2022-09-19T18:34:19,1663612459,716927659
7598744,2022-09-19T18:34:20,1663612460,716927660
7598744,2022-09-19T18:34:20,1663612460,716927660
7598744,2022-09-19T18:34:20,1663612460,716927660
7598744,2022-09-19T18:34:21,1663612461,716927661
7598744,2022-09-19T18:34:21,1663612461,716927661
7598744,2022-09-19T18:34:21,1663612461,716927661
7598744,2022-09-19T18:34:22,1663612462,716927662
7598744,2022-09-19T18:34:22,1663612462,716927662
7598744,2022-09-19T18:34:22,1663612462,716927662
7598744,2022-09-19T18:34:23,1663612463,716927663
7598744,2022-09-19T18:34:23,1663612463,716927663
```

18 39
String concat?

2022-09-20 0101
No string concat.

GK and I built different versions of the assembly. We reassigned pins to connect the SD card reader directly. 
Looks very good and shoddy at the same time.

We have a cluster of wires soldered to a header pin. Not pretty. Could use the battery negative terminal or something.

TODO:
We may need to disable the wifi and bluetooth.


01 10
Let's measure voltage of battery. 

01 14:
Voltage: 4.13-4.14v

2022-09-20 10 51:
Voltage: 4.12-4.13v

Did 10 readings.

2022-09-20 17 01:
Did a score of more readings
Voltage: 4.11-4.12v




2022-09-27
Tested and added code to make the Arduino RTC work
  RTC_PCF8523 (https://learn.adafruit.com/adafruit-pcf8523-real-time-clock/rtc-with-arduino)

  
2022-11-16 14:40:00
Just discovered that the local test Rainus is no longer glowing with the on LED.
As I assumed when I put in a non-spec 3v Energizer Lithium 12-2032, when voltage dipped below some threshold, the board shut down.
This must have hapened between November 9th (the last time I pulled data from the card, when the light was still on), and today.
Since I put the device outdoors on approximately October 19th (judging by the first data in [the spreadsheet](https://docs.google.com/spreadsheets/d/1Qej0Jb0RguejD68-Whe8UmjqHHGkIUU_zKdhaDspYHQ/), this shows that with a 3v non-spec battery, the device will work at LEAST 21 days straight, up to 28 days, assuming the battery went below the threshold today...

Let it be known that I put an [in-spec 16340 battery](https://www.amazon.com/16340-Battery-Batteries-2800-Pack/dp/B0BK4KY88J/) into the Rainus device at my house. at the above timestamp


2023-01-01
Some retroactive notes:
The in-spec battery did NOT hold up. Not sure if it was because I didn't charge it or if it was a trash battery at the time.
In fact, I went through two of these batteries and each lasted 1 week or less. I didn't check often, so not sure when the power cut out...

Before going to Thailand to check in on the other Rainus devices and meet with GK on 2022-12-08, I put in the other alkaline Duracell battery (3v rated). THAT one lasted a longer time than the other 16340 batteries. That said, by 2023-01-01, I noticed the battery was dead. 

Another BIG note:
Looking at the previous commit, you'll see that the latest batch of Rainus updates resets time!
This indicates that the line
`if (!rtc.initialized() || rtc.lostPower()) {`
was true and the RTC's time was adjusted to the compile time... which suggests that the RTC battery went below operational theshold...
This doesn't really make sense, and needs to be tested... like immediately. 
GK and I saw similar results in Thailand, though we assumed that the battery drained due moisture shorting.

2023-01-01 17:20:00
Now that I look over the data again, I see that not only did the RTC reset twice in the new dataset, but ALSO that it seems to have reset after I was already gone!
This doesn't seem to make sense. As far as I thought, if the main battery is plugged in, the RTC doesn't reset and ONLY resets if both batteries are out at the same time.

This indicates that my test device needs to go in and a documented, rigorous test should be done:

1. Take out RTC Coin Cell Battery (rtcbat) and 16340 Main Battery (mainbat) 
  - This should set the RTC to unpowered/not started.
2. Turn off the board and put in charged rtcbat and mainbat
3. Connect board to a computer with the latest rainus.ino in Arduino and flash it.
4. Press the rain button a few times over a few minutes.
  - Readings should increment in time as expected.
5. Remove mainbat. Wait a few minutes.
6. Put in mainbat.
7. Press the rain button a few times over a few minutes.
  - Readings should STILL increment in time as expected. Time should NOT have reset.
8. Remove rtcbat. Wait a few minutes.
9. Press the rain button a few times over a few minutes.
  - [ ] Verify what happens here. I expect that the time would have reset on every button press???
10. Put in rtcbat. Wait a few minutes.
11. Press the rain button a few times over a few minutes.
  - [ ] Readings should have reset again, BUT will now increase in time as expected.
12. Remove rtcbat and mainbat. 
13. Put in rtcbat and mainbat.
14. Press the rain button a few times over a few minutes.
  - [ ] Readings should have reset again, and will increase in time as expected.

Further, I'll need to comment out the battery time reset logic. If the RTC's `rtc.lostPower()` is true, it may still carry a memory of the last time???
I'm pretty sure if `rtc.initialized()` is true, the time has been wiped, though.

I should read the specs!

Either way, if the RTC had an issue in time, we should write that to the SD card. 
eg, if lostPower() is true,
```
1642488,2022-10-19T17:29:31,1666200571,719515771
1642488,2022-10-19T17:29:45,1666200585,719515785
LOST POWER. CURRENT TIME: 2022-10-19T17:29:51
```
and keep logging normally. Will need to check if `rtc.start();` needs to be called after that, though.


2023-04-27
Rolled-up update!

We got the blessing to do Rainus2!
Created the loggo project/service that can get arbitrary logs. Making the Rainus devices send HTTP POSTs when testing.

Will be making new versions of the Rainus devices. Alternate chips (non-pi RTC, etc), alternate batteries, added dc-dc converter???



2023-05-06
Soldered all the liligo boards to pins.
Noticed that they are all version 1.3!

Replaced the pi header PCF8523 with the HiLetgo one:
https://www.amazon.com/gp/product/B082LTHR28

Learning to use the Power Profiler Kit II:
https://www.nordicsemi.com/Products/Development-hardware/Power-Profiler-Kit-2


Hooked up Rainus to the PPK2 and found that idle Amp usage:
1-2mA
max spikes to 100mA

With a 2500mAh battery, it would last between 50 and 100 days.


2023-05-11
Ordered first version of boards from JLCPCB:
OrderId: Y1-6005729A

2023-05-17
Boards arrived! Extremely fast shipping. 
Put together one of the prototype boards.
Takeaways/discoveries/todos:
* Make sure the through hole diameters are larger. .6/.7 work, but they're a bit tight for the pins I have.
  * .9mm should be great.
* RJ12/13 connectors do NOT fit into JR45.
  * Order and use JR13 connectors Get the 6 pin 6 position ones.
* I routed the data cables backwards for the SD card reader...
  * Changed the Rainus compile code.
* No ground plane.
  * Rerouted connections and added groundplane.
* Battery power on Mother board awkwardly placed.
  * Routed power directly under the Lilygo's power inputs for short, easy-to-solder connections.
* Corners rounded for next version.
* Improved silkscreen layer
* Replaced/rerouted resistor. Using an 0805/2012 4.7K SMD Resistor
* Separated connections to different layers, to minimize roundabout paths.

2023-05-21
Put together one of the 10 mother/child boards!
Using ethernet cables to connect them.
Manually soldering conductors to through holes. Tedious process. I should use actual Ethernet jacks...

Just deployed the board outside with an 18650 batter that's measuring 4.14V

2023-06-10
Replacing the test rainus battery
Old Battery: 3.97V (.17V drop)
New Battery: 3.92V

2023-06-07
Rainus 1.2 boards ordered.

2023-06-17
Rainus 1.2 boards left LA import facilities! Should be here this week.
Need to try out different containers after a sample board is assembled.

Maybe different containers for the mother and child boards.
Child board is more water-sensitive, due to SD card and battery. I bought
`MAKERELE Wire Strain Relief NPT 3/8”Nylon Cord Grips Cable Glands Cable Gland Joints`
from Amazon, which should keep water ingress minimal with the child board.
I also ordered
`ANMBEST 10PCS M23 Shielded RJ45 Waterproof Cat5/5e/6 8P8C Connector IP67 Ethernet LAN Cable Connector Double Head Outdoor LAN Coupler Adapter Female to Female`
Which are laaarge, but should make the interface between the ethernet cables free from water ingress, too.

Idea will be to have a completely water-resistance child board module, which will consist of



                  __________________
LAN coupler      |child board in box|
==}-------------[|]-¬ ___           |
          strain |  L|   |[===]     |
          relief |   |___|    batt  |
                 |   []sd           |
                 |     card         |
                 |__________________|


I'll make 2x of these than the Rainus main boards, so that these can be swapped out and have their SD cards replaced in a non-wet-cave environment.

I'll have to build the ethernet cables AFTER they go through the strain relief gland, as the male ethernet plug will not fit through...


2023-06-22
Put together a mother board and 2 child boards to test out swapping out the child boards.
Issue found!

Looks like when we disconnect power from the board quickly, the RTC doesn't have enough time to swap power from vcc to battery:
https://www.nxp.com/docs/en/data-sheet/PCF8523.pdf (page 53-54). We should include an "rc network on the vcc pin"... So I need to figure out what that means and how to do it >_>

Furthermore, geokon and I talked about the possibility of simplifying this project by changing the RJ13 cable ffrom the rain gauge to two plugs.
That way, the whole Rainus system can be on a single board again, inside of a waterproof container, and have two connectors resistant to water ingress
to plug the rain gauge wires into.

Need to test how I can do that and how the process can be repeatable.


2023-06-25
[DHT 20 Seeed Temperature/Humidity Grove sensor](https://www.seeedstudio.com/Grove-Temperature-Humidity-Sensor-V2-0-DHT20-p-4967.html) working! The Lilygo board doesn't use the correct layout for its Grove connector, so I had to shift around the crimped wires.

Things to do/think about:
1. Power usage with the new sensor
2. If using sensor, we DO want to expose it to the surroundings. How to do it? Either have a slit in the box with the less-sensitive parts (if keeping the 2-box system)
3. If using sensor, and if sensor is borked, gonna log default -666.0 values for temp and humidity, but otherwise log, cuz it's a secondary measuring thing
4. If using sensor, and using two boxes, probably keep using the rain gauge RJ12 connector
5. If not using sensor, how to connect two separate wires from the gauge to the box in a waterproof way?
6. If using sensor, AND we want to use a single, waterproof box, how to connect SIX separate wires (4 for Grove, 2 for rain gauge) in a waterproof way to box?

2023-07-01
Designed and ordered the v2.2 Rainus boards!

This is what geokon and I decided:
This version of Rainus:
* Contained in one box.
* Made of the following sensors/parts:
ESP32 dev board
SD Card Reader/Writer + SD Card
PCF8523 RTC + CR1220 battery   <-- Modified to have a solder bump on the board's negative battery terminal
Seeedstudio Grove - Temperature & Humidity Sensor V2.0 (DHT20)
18650 Battery Holder + 18650 Battery
4.7k resistor
Rain Gauge
Rain-proof project box (~100X68X50mm)
Wire
* Will have the Temperature/Humidity sensor on the outside of the box, with its wires going through a drilled hole in the box.
* Will have two copper terminals extruding from the box through drilled holes. These are used for the Rain Gauge wires to connect to.
* The holes will be filles with water-proof epoxy/silicone/other sealant.
* The Rain Gauge wire will be stripped and split into two parts, with each soldered to an alligator clip, or similar.
* The battery holder, battery, and SD card will be easily accessible when the box is serviced.

The Rainus box will be wholly replaced when Nong does his rounds. The Rain Gauge's clips will be unclipped from the exposed terminals, the box will be replaced, and the clips will go on the new box's terminals.

The box will be taken to a safe, dry location and will have its 4 screws removed. Then, the 18650 battery and the SD card can be replaced.

2023-07-09
A couple weeks ago, I found Paul Price on youtube: https://www.youtube.com/@paulprice . He has long design and assembly videos for his electronics projects.
Great channel and I've been watching a bunch of his streams to prepare for Rainus 3 work.
On 2023-07-05, he came out with a video: https://www.youtube.com/watch?v=vbtSqaVAqRw
He built a data logger that looks like it matches all our needs!
I talked to him, and got a couple boards to do tests on.
If the Rainus 2.2 boards do not work for this phase of research, the Bee Data Loggers will be a fantastic fallback.
In the future, they'll be great boards to scale up the project.

I will still be designing the Rainus 3 board, but trying to find a niche that doesn't overlap with this board (waste of effort and it'll likely be too expensive, time-wise to just redo that board).
However, a board that matches or improves on the (miniscule) power draw of the Bee Logger, with a simpler power bus, using the small non-antenna ESP32 C3 chips will be a good design and assembly endeavor.

https://github.com/strid3r21, for reference!

2023-07-10
Received Rainus 2.2 boards!

2023-07-11
Desoldered all (-3) Rainus 2.1 boards to get the ESP32 dev boards free. Terrible experience. Needed to use a hot air gun and pry the dev boards off. 

2023-07-12
Had an issue where EVERY ES32 v1.3 board (even the new ones) was not flashing with the following message.
`A fatal error occurred: Unable to verify flash chip connection (No serial data received.)`
Which was weird, as I was actively getting Serial data in the Serial monitor with the boards running.
Searched around, saw that most people said it was a hardware issue. I thought that my desoldering method cooked the ESP32 chips, or the Flash chips.
However, because the new boards were also not flashing, this was unlikely (unless the new boards were shipped bad...?)

Anyway, I later realized that, when connecting the dev boards to my computer and Arduino IDE and selecting a Board and Port, there are 2+ choices for connecting.
Specifically, the USB ports:
* /dev/cu.usbserial-56581020151 Serial Port
* /dev/cu.wchusbserial56581020151 Serial Port // USE THIS ONE FROM NOW ON

In short, the wch... one was the one that DIDN'T give me upload errors.
I could have sworn that for the esp32 v1.2 boards either one worked, but my memory is hazy...


After the relief that the dev boards are a-ok, I put together one Rainus 2.2 board (without waterproofing/drilling the enclosures)

Spent the day touching the gauge terminals together and logging temperature and humidity around my path in Seattle. Looking good so far.

2023-07-13
Water stress-test:
* Put waterproofing silicone on the Rainus 2.2 components and breakout boards
* Drilled holes into the enclosure (two small holes for the rain gauge terminals, and a larger hole for the Grove wires)
* Put J-B Weld Plastic Bonder Epoxy in the egress holes
* Sealed the box and submerged it until water came over the seal and sealed Grove hole
* Attached the Rain Gauge (with wires stripped and soldered to copper alligator clips) to the exposed terminals on the outside of the box
* Set my sink to drip water into the Rain Gauge.

2023-07-14
The Rain Gauge activated every 12-14 seconds. 
Started at
0045
Ended at
1122

Approximately 38,220 seconds

That SHOULD be 2940 clicks

The rainLogOvernight.txt shows 2613 logs during that time!
Gonna do some data analysis!



Thoughts/improvements:
* When the Grove sensor is not connected, the Rainus doesn't work, and breaks when trying to initialize it. 
  I'll need to make my own version of the DHT.cpp file. If not initialized, gotta return default values, but let logging keep happening.
* geokon doesn't like the wires attached to the lid. I agree that it's not the best, but I'm thinking about ease of disassembly. Gonna try to run the wires UNDER the board and come out under the box.
* Gotta give the SD reader a little more room with its pins. Current angle makes it less-than-perfect during SD/battery swap.

2023-07-16
Wrote python script to parse rainus output.
Analyzed the drip data and found that the drip rate slowed down throughout the night. The result data looks good!

![overnight test graph](images/overnightDripTestBreakdown.png?raw=true "Overnight Drip Test Results")


2023-08-14
1st Rainus v2.2 adventures:
Had the same battery in it since 2023-07-12
Currently at 4.07v
Unfortunately... I'm not sure what the battery voltage was exactly when I started, but the other batteries, which had not been plugged in are all between
3.96 to 4.14 (most between 4.01 and 4.08)
That means that the battery, at worst, went down .7 more than the most charged battery.

That SEEMS like good news!
Not sure what the battery cutoff will be for the ESP32 board, but it will LIKELY last for more than 3 months, assuming a well-built battery.

Over that time, we logged about 38000 entries (2.4MB)!

Some days of operation, the Rainus withstood 16 to 47 degrees celcius and rain directly on the outside of the box and temp/humidity sensor!

Still ticking.

One thing to think about is the blackness of the box. If in direct sunlight, it may give weird temperature readings, as the temperature sensor is facing
the top of the box, which probably heats up extra when in direct sunlight. Maybe Rainus boxes meant for outdoor use should have a foil tape taped
under the rain sensor, so as not to heat up from direct sunlight.


Also, waiting for 4 rain gauges to arrive at my house.

My currect Rainus v2.2 status:
1 Complete
2 In Boxes, needing to get programmed
17 Out of boxes, need to have their boxes drilled and sealed, need to get programmed, and may need to have their terminal wires put on backwards,
so that the lid of the box has the sensor and terminals.

Learnings/TODOs
* Putting the terminals and sensor on the bottom side of the box, with wires routed under the circuit board looks nicer, but is a horrible pain to assemble. Pity to the ones that have to take the boards out to program them later...
* Need to order 12 alligator clips to send away to Thailand.
* I ran out of SD card readers! Surprising! But have the perfect amount for the 20 to be sent
* Need to order more SD cards, likely...
* The Grove wires need to be swapped very specifically ESP32-side. Otherwise, the ESP32 board and/or the temperature/humidity sensor gets PROBMEMATICALLY hot...


2023-08-20
Got news a couple days ago that the extra rain gauges are not coming to my house YET. Will see if that resolves soon.

Found a different DHT20 library to use for the temp/humidity sensors: https://github.com/RobTillaart/DHT20
Changed the code to log values if found and log default values if not found.

Found an issue with the RTC time setting... Unfortunately, the compile time is assumed to be UTC, but uses local time. I added a UTC offset in the code so that whoever compiles the sketch will set the RTCs to UTC time. This SHOULDN'T be necessary, now that the units have been set, but needs to be called out.

Cleaned up code. No more web/timer stuff. Hopefully it's a LITTLE cleaner...

2023-08-29
Another check of the battery we've been using in the test unit:
3.89v


2026-11-09 and 2026-11-10 — CH32V203 prototype and power investigation

The 20 ESP32-based loggers deployed in Thailand mostly failed within a year;
moisture and corrosion were common, and some units had unexplained failures or
unreliable readings. We started a new prototype on the nanoCH32V203 v1.1,
which has an RTC and microSD socket. The goal is a low-cost, maintainable
logger that records rain-gauge reed-switch closures for up to two years.

The board can now be built and flashed on macOS and Linux. A PA0-to-GND
closure produces an event record; the user verified records on the card. The
CSV columns are `chip_id,event_unix_utc,build_unix_utc`. The ID comes from
the chip's factory identifier, not the computer doing the flashing. The RTC
is initialized from the build time if needed. After a complete loss of power,
it may restart at the old build time, so timestamps can be wrong until reset
with a fresh build; the build time is a reference, not a trusted current time.

The current field firmware uses STOP and wakes on a PA0 falling edge. An
interrupt captures events even while an SD write is in progress, with a finite
queue. Ten events are buffered in RAM before writing the card. Power loss can
discard a partial batch, and an interrupted SD write can damage more data.
The blue LED can be disabled at compile time; with it enabled, repeating
groups of 2, 3, 4, or 5 flashes indicate RTC, SD mount, queue overflow, or SD
write errors respectively. The debug USB build stays awake and is not the
field power measurement.

On cold power-up, the RTC sometimes failed to synchronize (the temporary
diagnostic reported eight flashes), although pressing reset fixed it. Longer
RTC synchronization waits did not fix it. Selecting the LSE source and
enabling the RTC in separate register writes fixed the observed cold starts;
several cold starts and the normal firmware were checked successfully. This
is consistent with the documented ordering requirement, though a few bench
trials do not establish long-term reliability.

With a Nordic PPK2 supplying 5 V to the board and a Gigastone 32 GB microSD
card, we measured the following settled currents. These are approximate
whole-board measurements, not individual chip or card specifications:

For the updated cross-test summary including November 27's no-SD results,
see the [consolidated idle-current table](ch32v203/POWER_AND_ENCLOSURE.md#idle-current-results-at-a-glance).

| Test firmware and condition | Current at 5 V |
| --- | ---: |
| Minimal standby, no SD card, RTC off | 32 µA |
| Same standby, card inserted but not initialized | ~1 mA |
| Card initialized, standby, RTC off | 1.14 mA |
| Card initialized, STOP, RTC off | 1.10 mA |
| Same STOP test with logger-like GPIO configuration | 1.09 mA |
| Earlier normal logger sleep sequence, card present | 1.95 mA |
| WFI experiment, card present; did not wake on PA0 | 1.07 mA |
| Revised WFE experiment, card present; PA0 wake worked | 1.05 mA |
| Normal logger with revised WFE, card present; PA0 wake worked | ~1.1 mA |

The WFE revision clears a pending event before sleeping and checks for an
edge while entering sleep. It reduced measured idle current without losing
the observed wake behavior; the exact cause of the earlier higher current
is not proven. A roughly 28 mA peak was seen during activity, plausibly an SD
write, but its duration and attribution were not measured. The card/no-card
comparison strongly motivates testing cards and storage alternatives, but
does not isolate card current from pin and initialization effects.

Archived test sources and reconstruction instructions are in
`ch32v203/experiments/2026-11-rtc-and-power/`. The stripped-down standby
program is also kept in `ch32v203/power_floor/`. Several diagnostics cannot
log events and deliberately stop the RTC; they are not field firmware. See
`ch32v203/POWER_AND_ENCLOSURE.md` for the power and enclosure notes.

Still to do: compare SD cards under the same conditions and measure energy per
write; test exact event counts with the actual wired gauge, including events
during writes and around sleep entry; test abrupt power loss and SD recovery;
address clock setting after power loss; evaluate durable low-power storage,
the complete battery/power path, and moisture protection. Two-year operation
remains a target, not an established battery-life result.

2026-11-12 — SD card measurements and startup investigation

The Gigastone card's observed write interval was approximately 200 ms with
about 2.5 mC of total measured charge. A separate, unbranded 4 GB card gave
approximately 190 µA whole-board idle current. The role of card capacity,
controller, firmware, and board interaction is not established.

A 64 GB SanDisk Extreme caused the normal logger to repeat the three-flash SD
mount error, despite the Mac reporting an MBR partition map, 512-byte device
blocks, and a partition labeled FAT32. Read-only diagnostic firmware located
the first failure before CMD0: the driver waited for an SPI-ready indication
before sending the command that switches the card into SPI mode. Bypassing that
check made it mount after RESET but initially still fail after a cold start.
A 100 ms delay alone did not fix the original pre-command ready check; adding
that delay to the bypass still failed cold. Retrying CMD0 after the bypass and
delay mounted the card in a cold-start test and after RESET. The exact reason
the first CMD0 response was unexpected is not known.

The normal driver now includes that startup delay, skips the pre-CMD0 ready
check, and retries CMD0 for a bounded period. Existing host tests pass. With
the normal logger flashed, the user reported no startup error flashes and
confirmed that event logs appeared on the SanDisk card. Repeated cold starts,
previously working cards, and longer logging runs remain to be verified before
deployment. The read-only diagnostics and their blink codes are archived in
`ch32v203/experiments/2026-11-sd-mount/`.

2026-11-13 — SD card comparison

The user compared five microSD cards with Rainus. Each was formatted on the
Mac using `diskutil eraseDisk FAT32 RAINUS MBRFormat /dev/disk4` for that
session. The disk identifier must be rechecked for each card: `eraseDisk`
erases the selected whole disk. The supply voltage, firmware/LED setting,
and precise PPK2 selection boundaries were not stated with these results;
the currents should be treated as whole-board observations, not isolated
card measurements.

| Card | Idle | “Log” current | Write peak | Write current over interval | Total charge in interval |
| --- | ---: | ---: | ---: | --- | ---: |
| Lerdisk 2 GB | 222 µA | 1.5 mA | 30 mA | ~8 mA over 600 ms | ~4.8 mC |
| Lerdisk 4 GB | 225 µA | 1.5 mA | 30 mA | ~8 mA over 550 ms | ~4.4 mC |
| Lufasn-D 4 GB | 735 µA | 1.4 mA | 22 mA | 8.8 mA average over 472 ms | ~4.15 mC |
| Cloudisk 4 GB | 233 µA | 1.7 mA | 25 mA | 7 mA average over 550 ms | ~3.85 mC |
| Bliksem Pro Plus 8 GB | 707 µA | 1.84 mA | 43 mA | 22.8 mA average over 325 ms | ~7.41 mC |
| Eastbull 4GB | 232 uA | 1 mA | 26 mA | 10mA over 430 ms | 4.28mC |
| Eastbull 4 GB — low-power STOP, fresh-card A2 write (Nov. 28) | 173 µA | — | — | 10.3 mA average over 570 ms | 5.9 mC measured |
| Eastbull 4 GB — low-power STOP, later partial A2 write (Nov. 28) | 173 µA | — | 26 mA | 10.13 mA average over 414 ms | 4.19 mC measured |

The original five-card charge figures are calculated as current × time, assuming the reported
current is the average over the entire selected interval. They include idle
current during that interval, and are not the incremental write-only charge.
If the short peak was outside the averaged interval, its charge is excluded.
The user added the earlier Eastbull row on November 28; the two dated low-power
STOP rows retain the newer directly reported charges as separate measurements.
Both newer writes were triggered through A2, with buffered event counts not
specified; their selections may also include the acknowledgment flashes.
They are not full 32-event automatic-write measurements. The newer A0 activity
charge is about 10 µC, with no window duration reported. Detailed results are
recorded in the November 28 full-logger entry below.
The user observed that the log-entry waveform has a peak, falls, then rises
again in a smaller, slower peak before declining. Its cause has not been
isolated. Measurements of multiple units, cold starts, successful logs, and
longer runs are still needed to assess repeatability and reliability.

The user later measured approximately **625 µC for an event without an SD
write**, with the event LED on. This is whole-board charge over the selected
activity interval; its duration and how much of the charge is above the idle
baseline were not specified. It is a measurement of the earlier firmware,
which lit the LED for 100 ms on every event. The firmware was changed so the
LED is on during batch SD writes instead, while retaining error flashes.
The 625 µC value must not be assumed to apply to the new firmware without a
new measurement.

The SD-write LED was subsequently removed as well. The blue LED now stays off
during normal event capture and batch writing, but still flashes error codes
when `RAINUS_LED_ENABLED` is set to 1.

With normal-operation lights off, the user subsequently measured a Lerdisk
card at a **1.14 mA peak and 22.6 µC total charge for a log event**, and a
**22.8 mA peak and 3.24 mC total charge for an SD write**. The card capacity,
supply voltage, measurement durations, and whether the write selection
includes the triggering event were not specified for this measurement. These
are whole-board charge readings over the selected intervals, including idle
current; they should not be added to a continuous idle estimate without
accounting for that overlap.

The user also tested appending to a file with approximately **6,300,000
entries**. The observed operation took approximately **15 seconds** and
used **113 mC** of measured charge. The card, supply voltage, selection
boundaries and exact contents or layout of the test file were not specified
with that result. For comparison, the current logger opens `RAINLOG.TXT`
in append mode and closes it for each batch; the cause and repeatability of
the long append still need investigation.

2026-11-16 — Firmware readability and reliability review

Refactored `rainus.c` so the deployment loop waits for one timestamp, adds it
to the batch and writes every ten events. Queue/fault handling now lives in
`wait_for_event()` and the existing STOP/WFE sequence is isolated in
`sleep_until_switch_event()`, including its pending-edge check. Added comments
explaining the hardware event, interrupt masking, compiler barriers and the
different purposes of the interrupt queue and SD batch. Error codes now have
names; terminal errors disable further switch interrupts while retaining
blocking diagnostic flashes and optional USB status. Normal LEDs stay off.

Chip ID conversion now uses `snprintf` with `%02X` for readability. RTC comments
explain the control/status register, clock-domain handshakes, timeout policy,
fractional ticks and output pointer. The timeout counters use explicit checks
and decrements. The backwards-time check still treats a decreasing reading as
a fatal fault; its comment no longer suggests rollover is expected in normal
deployment. CSV data, batching, clock setup and storage lifecycle are preserved.

`ch32v203/CODE_REVIEW.md` records the reasoning and concrete remaining issues:
repeated append traversal, RTC waits inside the interrupt, unbounded SPI flag
polling, terminal-only fault policy, RAM loss and build-time fallback on cold
boot. Keeping a file open with per-batch sync remains a candidate change, not
part of this refactor. Host checks do not verify wake behavior or power; a new
hardware comparison is still needed.

Validation: debounce, ID and FAT16/FAT32/CSV host tests passed. Field and USB
debug builds passed with LEDs both enabled and disabled; generated field code
retains the two wait instructions and pending-edge check. No flash was done.

2026-11-22 — Retained SD append cursor experiment

The user tested 6,300 files with 100 records each, then let Rainus create a new
`RAINLOG.TXT`. Initialization appeared unchanged. The first write took **10.63 s
and 83.71 mC**; subsequent writes took the usual **400–600 ms and 3.26 mC**.
This measures the whole first operation, not creation separately from data
writing, allocation or sync, so the reason for the initial delay is not yet
isolated.

Implemented an open-once logging session: the first batch opens or creates
`RAINLOG.TXT`, then every batch appends and calls `f_sync()` while retaining the
FatFs `FIL` object in RAM across STOP sleep. The first open can still be slow;
later batches no longer repeat directory lookup and end-of-file traversal.
Added `log_close()` for explicit cleanup and tests. Normal operation keeps the
file open. CSV/header behavior, ten-event batching, SPI speed, capture, LEDs
and sleep are unchanged. Open/write/sync failures still stop the logger with
error 5. Root README edits and the user's log-generation script are untouched.

Host tests passed on FAT16 and FAT32, checking exact CSV contents, one header,
per-batch sync, explicit close/reopen, sector/cluster crossings and propagation
of a sync failure. For a 3 MiB seed file, the first batch read 26 sectors on
FAT16 and 51 on FAT32; later batches read at most 3 sectors on both. Closing
and reopening restored the traversal cost (28 and 53 sectors respectively).
These are simulated disk reads, not card timing or power measurements. The
field build uses 856 bytes of static RAM, 40 bytes more than before. Field and
USB debug builds passed. Hardware comparison and SD record verification are
still needed; no flash was done.

2026-11-22 — Startup preparation, manual service flush and batch-size trials

The user confirmed the retained-cursor change on a `RAINLOG.TXT` containing
6,300,000 entries: initialization completed normally, the first ten-event write
took approximately 15 seconds, and subsequent writes took approximately
500 ms. This supports moving the initial traversal to startup while retaining
the open cursor for data batches.

Added idempotent `log_open()` and called it after mount during startup. It
opens or creates the file without a CSV header; the header is written with
the first nonempty batch. Empty writes now return success without SD I/O.
Automatic batching is controlled by LOG_BUFFER_LENGTH, default 10, through
the Makefile and `LOG_BUFFER_LENGTH=64 ./deploy.sh` deployment override.

PA2/A2-to-GND requests a partial flush through its own debounced, falling-edge
interrupt. Tips and service markers share a FIFO so older queued tips precede
the flush. Both input interrupts have equal priority; they cannot preempt one
another while updating the queue or reading the RTC. Both pins are configured
as wake events and checked in the pending-edge test before STOP. Capturing
continues during startup preparation, writes and success flashes. An overflow
retains error 4, RTC faults error 2, and file/write/sync faults error 5.

The main loop writes the actual pending count for a manual request, resets it
only after success, and continues logging. An empty request does no SD work.
Success gives two 75 ms blue flashes, controlled by the existing master LED
toggle; automatic logging stays dark. Later events are collected for the next
batch. Both input interrupts are disabled on terminal faults. USB saved counts
now add the actual number of records written, including partial batches.

The per-line `f_write()` calls and sector-buffered FatFs path are preserved.
The README describes comparing 10/32/64/128-event batches using charge per
record with the selected interval's idle charge subtracted. Only ten-event
charge has been measured so far; no new optimal size is claimed.

Validation: host tests passed at batch lengths 1/10/32/64/128, covering separate
debounce states, FIFO marker ordering, wraparound and overflow; startup open,
empty/partial batches, exact CSV contents, cursor retention and sync failure
on FAT16/FAT32. Field and USB debug builds passed at 10/32/64/128, plus both
LED-disabled variants. A zero batch length is rejected. Generated field code
checks both EXTI lines (mask 0x5) between the two waits. Default field static
RAM is 1,004 bytes and flash is 8,828 bytes. No flash or new board measurement
was performed; startup timing, PA2 wake/acknowledgment, logging after a service
request and idle current still need a hardware check.

2026-11-23 — Manual save confirmation and SD-driver readability

The user reports that the code looks good and manual save works. This is a
bench confirmation of the PA2 service feature, not a new measurement of idle
current, flush charge or every simultaneous-input case.

Recent storage results, summarized here for context (not new runs):

- The original large-file test used about 6,300,000 entries and took roughly
  15 seconds / 113 mC for an append operation with the earlier access pattern.
- With 6,300 files of 100 records each, creating the new `RAINLOG.TXT` in the
  first batch took 10.63 seconds / 83.71 mC; later batches took 400-600 ms /
  3.26 mC. Creation, lookup, allocation and writing were not timed separately.
- After keeping the file open, the user tested a single 6,300,000-entry file:
  the initial lazy-open batch still took about 15 seconds, while subsequent
  batches took about 500 ms. This confirmed the retained cursor's benefit.
- File preparation has since moved to startup, and PA2 can flush the current
  partial batch and continue logging. LOG_BUFFER_LENGTH remains configurable,
  defaulting to ten; 32/64/128-event charge comparisons are still pending.

Refactored `sd_spi.c` for readability. Helpers now describe SPI byte exchange,
card deselection, waiting for readiness, selecting the fixed socket and sending
an SD command. Named constants explain command indexes, R1 response values,
dummy bytes, packet CRC/end-bit bytes, data tokens, sector size, address flags,
GPIO assignments and polling limits. Comments describe the four initialization
stages, why CS is driven LOW/HIGH, why reading sends dummy bytes, and why data
CRC bytes must still be transferred even though they are not checked.

Replaced the nested CRC ternary and postfix polling countdown with explicit
control flow and shared the byte/sector address conversion between reads and
writes. Removed a redundant include. The tested command order, argument and
CRC values, GPIO order, SPI speed settings, delays, retry counts, CMD0 ready
exception and reset retries are preserved. FatFs interfaces and error codes
are unchanged. The outer ready poll retains its initial attempt plus the
configured retries, including the final busy-result delay.

Hardware polling is not a software lock. The card can report busy while it
programs flash; bounded waits let failures reach FatFs and Rainus's terminal
error handling (mount error 3 or file access/write/sync error 5). This is fault
reporting rather than automatic recovery. The inner TXE/RXNE byte waits remain
unbounded; changing that behavior is deliberately separate from this pass.

Validation: existing independent-debounce/queue, chip-ID and FAT16/FAT32 log
tests passed, including startup open, empty/partial batches, retained cursor
and sync failures. Field and USB-debug builds passed. Compared the old and new
drivers with the same other sources, build timestamp and compiler settings:
field binary size changed from 8,828 to 8,820 bytes; USB-debug from 11,168 to
11,164 bytes. Reviewed the packet bytes, address conversion, polling counts,
chip-select transitions and explicit delays against the prior driver. The
compiled binaries are not byte-identical; these are size comparisons, not new
hardware timing or energy measurements. Host filesystem tests do not exercise
the actual SPI peripheral. No flash or new power-profile run was performed.

2026-11-25 — Collection timestamps and explanations for general programmers

A2 now saves pending sensor rows followed by a three-column collection marker:
`,<button_unix_utc>,`. Its ID and build-time fields are empty; the middle
field uses the RTC time captured at the accepted A2 press, even if an earlier
SD operation delays processing. An empty buffer still gets a marker. Earlier
queued tips precede it and later queued tips remain for subsequent batches.
The new `log_write_manual_flush()` shares the automatic writer's internals,
adds the marker, and syncs once for the combined operation. It creates the
usual header if a collection marker is the first record. The buffer clears
and the existing two-flash acknowledgment occurs only after success. A failed
write/sync stops with error 5; the pending count is not cleared or acknowledged.
USB's saved count still counts sensor tips only. Automatic sensor rows and the
default batch length of ten are unchanged.

This is an RTC reading, not a trusted reference timestamp. To assess drift,
write down trusted UTC when pressing A2 and compare it with the marker later.
Exclude empty-ID rows when counting sensor events. No clock adjustment or
reset-detection policy was added.

Expanded the Rainus-owned compiled sources and configuration comments for a
reader who knows programming but not embedded terminology. Each module now
explains its purpose/data flow. SD documentation starts with the four wires,
voltage levels, simultaneous byte exchange and why reading requires sending
bytes. It defines command numbers, R1 status, CRC checksums, the card's power/
address information word and erase groups. Helpers/constants now describe
their purpose rather than abbreviating the SD specification's terms. Clock,
input queue, interrupt, sleep, ID and configuration comments explain hardware
registers, return values and caller responsibilities. Removed an obsolete
commented-out USB descriptor entry; corrected reversed endpoint-direction
comments without changing the descriptor bytes. Hardware/library-required
identifiers and upstream filesystem sources remain intact.

Validation: host debounce/queue, chip-ID and FAT16/FAT32 tests passed at batch
lengths 1/10/32/64/128. Added marker-only/partial/repeated collection tests,
full automatic batches followed by collection, later sensor logging, exact CSV
ordering/header contents, one sync per manual request, preserved queued A2
timestamps, and injected write/sync failures. Retained-cursor large-file tests
still use at most three sector reads per tested batch, versus startup reads
of 25 (FAT16) / 50 (FAT32) for a 3 MiB file. These are mock-disk counts, not
new timing or energy measurements.

Field and USB-debug builds passed at 10/32/64/128, plus both LED-disabled
variants; zero batch length is rejected. At length ten, field flash is 8,900
bytes with 1,004 bytes static RAM; USB-debug flash is 11,244 bytes with 1,328
bytes static RAM. Source-token comparisons confirm SD changes are only
comments and 39 consistent identifier renames, with every operation/numeric
value retained. RTC operations match after helper/constant substitutions;
the sleep sequence also matches after flag renames, including both input
lines in the pending-event check. USB and clock/filesystem configurations
have unchanged code tokens. Deployment-script syntax and diff whitespace
checks passed. No board flash or new power measurement was performed. The
marker format, press time and acknowledgment still need a hardware check.

2026-11-26 — Batch-size charge measurements and deployment energy model

Recorded the user's latest bench reports on another Rainus unit, triggered
with a button on a breadboard. No new measurements were made while writing
this entry. The reported idle draw is **225 µA**, equivalent to **225 µC per
second**. A capture that does not write the SD card takes approximately
**70–80 ms and 24 µC total charge**. Actual rain-gauge contact duration and
bounce have not yet been compared with this button test.

| Events per automatic batch | Write duration | Total charge in write window | Write-window charge per stored event |
| ---: | ---: | ---: | ---: |
| 2 | 431 ms | 2.81 mC | 1,405 µC |
| 10 | 433 ms | 3.01 mC | 301 µC |
| 20 | 474 ms | 3.23 mC | 161.5 µC |
| 32 | 503 ms | 3.44 mC | 107.5 µC |
| 64 | 666 ms | 4.80 mC | 75 µC |
| 128 | 850 ms | 6.64 mC | 51.875 µC |
| 256 | 1,288 ms | 9.95 mC | 38.867 µC |

The per-event column divides the measured write-window charge by batch size;
it is not the whole logger's energy per event. No repeated-run distribution
or separately isolated card-only current was supplied. Automatic operation
does not light the LED in this firmware; manual A2 acknowledgments and error
flashes are separate from these automatic-write comparisons.

Ordinary least-squares fits to all seven reported points, with N = batch size:

- `Q_write(N) = 2.7423804 + 0.028678393*N` mC, R² = 0.99577.
- `t_write(N) = 0.41218614 + 0.0034369083*N` seconds, R² = 0.99679.

The useful interpretation is a largely fixed charge/time cost for each save,
plus a smaller cost for each additional row. These fits describe the bench
observations; they are not a guarantee of future SD latency or repeatability.
The measured range is N=2–256; larger sizes are extrapolations.

For the deployment model, assume the earlier 5 V PPK2 supply setup, a 75 ms
capture window, and that reported charges include the idle baseline. Subtract
that baseline from each activity before adding it to continuous idle draw.
Capture excess is `24 - 225*0.075 = 7.125` µC. Treat capture and write windows
as separate; overlap would slightly overestimate capture energy. At a mean
interval T seconds between events, the fitted average input current becomes:

`I_average(N,T) = 225 + (35.030089 + 2649.6385/N)/T` µA.

At one event every five seconds: `I_average(N) = 232.00602 + 529.92770/N` µA.
For N=256 this is **234.08 µA**, or **1.1704 mW at 5 V**. Direct use of the
measured N=256 window instead of the fit gives 233.97 µA. The fitted model
leaves less than 0.9% possible runtime gain from increasing batch size beyond
256 alone. A practical recommendation is **N=256**, using 1,024 bytes for the
timestamp batch and saving every 21 min 20 s at one event per five seconds.
No firmware default was changed: Makefile/deploy still default to ten. Set
`LOG_BUFFER_LENGTH=256 ./deploy.sh`; the guarded value in rainus.c is only a
fallback and does not override the build setting.

Battery scenarios use **90% conversion efficiency** to regulated 5 V and
**80% usable battery energy**. These percentages are chosen assumptions, not
measured properties of a battery/power circuit. At T=5 seconds:

`deployment_days(N) = 6000*pack_energy_Wh / (232.00602 + 529.92770/N)`.

| Pack scenario | Energy before reserve/conversion | Fitted deployment at N=256 |
| --- | ---: | ---: |
| One 2,500 mAh 18650, 3.7 V nominal | 9.25 Wh | 237 days |
| One 3,500 mAh 18650, 3.7 V nominal | 12.95 Wh | 332 days |
| Three alkaline D cells, 15 Ah/cell and 1.2 V average discharge voltage assumed | 54 Wh | 1,384 days / 3.79 years |
| Three D cells, illustrative 12–18 Ah/cell range at the same average voltage | 43.2–64.8 Wh | 3.03–4.55 years |

The D-cell capacities/average voltage are illustrative scenarios, not measured
or manufacturer-guaranteed ratings for these deployments. In series, voltages
add while Ah capacity remains that of one cell. These energy budgets do not
establish field service life: battery self-discharge, aging, real converter
idle draw/efficiency, voltage cutoff, and cave-environment failures are not
independently modeled. See [the power notes](ch32v203/POWER_AND_ENCLOSURE.md#measured-batch-charges-and-runtime-model--2026-11-26)
for the calculation and the power-source comparison.

The accompanying power-source review retains alkaline D cells and protected
18650 packs as sensible cost-focused options. 21700 Li-ion cells are an
incremental alternative: two 5 Ah cells provide about 36–37 Wh (a modeled
2.5–2.6 years with the assumptions above). Industrial primary lithium-thionyl
chloride D cells offer a significant size/weight improvement, at higher cost;
an Ansmann ER34615H specifies 3.6 V / 19 Ah / 103 g, with capacity measured at
1 mA to 2 V rather than Rainus's pulse waveform. Taiwan/Thailand sourcing
examples and dated prices are in the power notes. No battery, converter or
supplier was bench-validated in this review. All options need a suitable
external regulated 5 V path for the requested header connection. Converter
idle current and low-load auto-shutoff can outweigh further batching gains;
test the full power path with the PPK2 before choosing the deployment pack.

2026-11-27 — Normal RTC/wake/RAM logger with SD software disabled

The user observed **125 µA idle** after starting the normal Rainus firmware,
waiting for sleep and then removing the SD card. Voltage/card details were
not restated. This is distinct from the earlier 32 µA no-card diagnostic,
which used standby with RTC, RAM retention and input wake disabled.

Added a reproducible `SD_ENABLED=0` power-comparison build of `rainus.c`.
It keeps normal RTC initialization, PA0 and PA2 interrupts, debounce, the
input queue, timestamp RAM batching and the existing STOP/WFE sleep path.
SD driver/FatFs/CSV sources, initialization, mount/open and writes are
excluded. Diagnostic batches are volatile so the compiler still performs
the RAM timestamp writes. Each full batch or A2 press discards the batch;
A2's two flashes acknowledge discard, not saving. No records are retained
across reset/power loss or exported by this diagnostic.

This comparison deliberately leaves the MCU regulator's normal STOP setting
unchanged. The SD socket remains physically powered; measurement requires
an empty socket. SPI pins are not configured by the excluded driver, which
is another difference from the initialized-then-removed-card observation.

`make -B build SD_ENABLED=0 DEBUG_USB=0 LOG_BUFFER_LENGTH=32` produces
`rainus_no_sd.bin`, separate from `rainus.bin`. The deployment script accepts
the same settings through environment variables and selects the matching
binary. SD defaults to enabled; `SD_ENABLED=1 ./deploy.sh` restores normal
logging. `make clean` removes build products for both variants. Instructions
are in `ch32v203/README.md` and the power notes.

Both SD settings and both USB settings build at batch 32. The no-SD field
diagnostic uses 2,836 bytes flash and 468 bytes static RAM; its binary retains
the 128-byte timestamp batch and excludes filesystem/disk operations. Host
debounce/queue, chip-ID and FAT16/FAT32 tests passed. Mock deployment checks
confirmed that each SD setting selects its matching binary and invalid values
are rejected; cleaning removes both variants' build products. Flashed the
no-SD field build to the connected CH32V203 successfully through USB1;
the programmer reported image written and rebooted the board. Asked for a
cold-start 5 V PPK2 idle measurement without a card and a switch-wake check;
the subsequent idle results are below. Switch-wake results remain pending.

The user subsequently measured the same no-SD diagnostic at **about 225 µA
with the card still inserted but unused**, and **about 125 µA with the card
removed**. The results follow the requested 5 V PPK2 test, although voltage
and card model were not restated in the reply. Thus card presence adds
approximately 100 µA in this configuration. At the report's precision,
skipping SD initialization with an empty socket gives the same baseline as
initializing the normal application and then removing the card.

For this tested configuration, the 125 µA board baseline accounts for about
56% of the 225 µA total; card-dependent draw accounts for about 44%. Removing
the card helps substantially but does not reproduce the old 32 µA standby
floor, where RTC, RAM retention and input wake were off. The component-level
breakdown of the remaining 125 µA has not been measured. The MCU's lower-power
STOP regulator configuration is a candidate for a separate test; it has not
been enabled or flashed as part of this comparison.

2026-11-27 — Low-power regulator and RAM-voltage STOP diagnostics

Added two reproducible no-SD STOP comparisons, leaving the normal logger's
defaults unchanged:

| Build setting | MCU internal regulator in STOP | RAM voltage | Binary |
| --- | --- | --- | --- |
| `SD_ENABLED=0 STOP_POWER=low` | Low-power (`LPDS=1`) | Normal | `rainus_no_sd_low.bin` |
| `SD_ENABLED=0 STOP_POWER=low_ram` | Low-power (`LPDS=1`) | Low (`RAMLV=1`) | `rainus_no_sd_low_ram.bin` |

Both require `DEBUG_USB=0`. They keep the RTC, PA0/PA2 inputs, debounce,
timestamp queue/batch and proven WFE sleep sequence. GPIO configuration and
STANDBY retention options are not changed. The RAM-voltage bit is explicitly
cleared in the regulator-only experiment so an ordinary reset after the
low-RAM experiment cannot carry that setting into the first test.

Each experimental build checks a 64-byte known RAM pattern after sleep;
six repeating flashes signal a mismatch. A2 checks that at least two whole
RTC seconds elapsed since startup/the previous A2 check, then gives its usual
two-flash acknowledgment and discards the RAM batch. Leave at least three
seconds before the first A2 request and between requests; pressing too soon
also produces the repeating two-flash RTC error. This checks coarse clock
progress and a small RAM region, not RTC drift or every byte of RAM. Both
builds discard events and save no data.

Built all six supported SD/USB/STOP combinations at batch length 32; invalid
experimental settings are rejected. Host event/debounce, chip-ID and
FAT16/FAT32 tests passed. Mock deployment checks confirmed the matching binary
and forwarded STOP setting; script syntax and cleanup checks also passed.
The low-regulator build uses 2,972 bytes flash and 532 bytes static RAM; the
low-regulator/low-RAM build uses 2,988 bytes flash and 532 bytes static RAM.

The first USB attempts failed before writing, including a bootloader-interface
claim failure. After the user fully unplugged/reconnected and entered BOOT/RST
again, the programmer successfully wrote **`rainus_no_sd_low.bin`** and rebooted
the CH32V203. The low-RAM build is prepared, not yet flashed. Asked for a 30 s
idle reading with an empty SD slot and PPK2 alone at 5 V, followed by PA0/A2
wake checks. Current/wake results are pending; the comparison baseline is the
previous **125 µA** no-SD, normal-regulator STOP measurement.

PA0's `WKUP` label denotes a separate dedicated STANDBY wake input. These tests
continue using the ordinary falling-edge external event/interrupt for STOP.
Dedicated WKUP uses a rising edge and forces a pull-down when enabled, so the
existing switch-to-GND wiring needs separate consideration before using that
path. See the README's low-power STOP section and the consolidated idle-current
table in `ch32v203/POWER_AND_ENCLOSURE.md` for commands, results and restore.

2026-11-28 — Low-power STOP regulator: 73 µA idle; controlled RTC/RAM check passed

The user measured `rainus_no_sd_low.bin` (`SD_ENABLED=0 DEBUG_USB=0
STOP_POWER=low`, normal RAM voltage) with no SD card inserted:

| Window | Current | Duration | Charge |
| --- | --- | ---: | ---: |
| Idle before the fault | 73 µA | — | — |
| A0-to-GND activity | 165.15 µA average; 492 µA peak | 49 ms | 8.09 µC total |
| A2 LED-on/error activity | 1.04 mA average/max | About 160 ms | Not separately measured |

The idle reduction versus the earlier 125 µA empty-slot normal-regulator STOP
test is **52 µA / 41.6%**. The reported A0 average and duration imply 8.09 µC,
consistent with the charge reading. Its baseline portion is approximately
3.58 µC, leaving **4.51 µC extra charge** for that activity. No SD card or
storage activity is included, and this does not validate timestamp capture.

The user confirmed that A2 causes **pairs of flashes to repeat indefinitely**,
not just the successful one-time acknowledgment. This is the terminal RTC
error. In this diagnostic, code 2 can mean a failed RTC synchronization,
backwards timestamp, or the added clock-progress check seeing less than two
whole seconds since startup/the previous A2 check. Asked for a reset, ten
seconds with both inputs untouched, then one brief A2-only press, to separate
the fault from closely spaced presses or earlier A0 handling.

The user performed that controlled retest and reported **two flashes, then
the LED stayed off**. Thus the RTC-progress check and 64-byte RAM-pattern
check passed after the ten-second idle period. The earlier failure is consistent
with the diagnostic's minimum-spacing check being tripped by nearby A2 inputs;
the exact cause is unconfirmed. This shows clock progress across idle, not RTC
accuracy or long-term stability. No default firmware setting has been changed.
The low-voltage RAM variant remains prepared but unflashed; requested USB1
bootloader mode for that second comparison.

Current between error flashes was reported as `0.980 µA`; the unit/selection
is unconfirmed. The error loop stays awake using blocking delays, so this is
not a measurement of normal STOP idle. Full measurement notes and the updated
comparison table are in `ch32v203/POWER_AND_ENCLOSURE.md`.

The user then entered USB1 bootloader mode. Successfully flashed the prepared
**`rainus_no_sd_low_ram.bin`**; the programmer reported the image written and
rebooted the CH32V203. This adds low-voltage RAM retention (`RAMLV=1`) to the
already-tested low-power STOP regulator (`LPDS=1`). Requested the same empty-SD,
5 V PPK2 idle measurement after 30 seconds, followed by PA0 activity and a
well-spaced A2 check. Results for this second setting are pending.

2026-11-28 — Low-voltage RAM STOP result: 72 µA; A2 check passed

With `rainus_no_sd_low_ram.bin` (`SD_ENABLED=0 DEBUG_USB=0 STOP_POWER=low_ram`)
and no SD card inserted, the user reported:

| Window | Average current | Peak current | Total charge |
| --- | ---: | ---: | ---: |
| Idle | 72 µA | — | — |
| A0-to-GND activity | 163 µA | 481 µA | 8.5 µC |
| A2-to-GND acknowledgment | 950 µA | 1.12 mA | 231 µC |

The user confirmed that A2 gave **two flashes, then stayed off, with current
returning to idle**. The coarse RTC-progress and checked 64-byte RAM-pattern
tests passed in this trial. No repeating error pattern was reported.

The no-card idle comparison is now **125 µA normal STOP → 73 µA low-power
regulator → 72 µA low-power regulator plus low-voltage RAM**. The regulator
change accounts for 52 µA (41.6%); the additional RAM-voltage change accounts
for only 1 µA (1.4% relative to 73 µA). With single measurements, that last
difference may be measurement/run variation; repeatability is untested.

New event-window durations were not supplied. Assuming the averages and charge
readings describe the same selections, they imply about 52 ms for A0 and
243 ms for A2. Subtracting the 72 µA baseline gives approximately **4.75 µC
extra for A0** and **213 µC extra for A2**. The latter includes the two LED
acknowledgment flashes, not an SD write. Both no-SD diagnostics discard events;
their charge readings are not a complete deployment energy budget. Normal SD
logger defaults remain unchanged. Updated the README and consolidated power
table; no firmware code or flash action was needed to record these results.

2026-11-28 — Full SD logger with low-power STOP regulator flashed

Enabled the regulator-only STOP option for the real SD logger:
`SD_ENABLED=1 DEBUG_USB=0 STOP_POWER=low LOG_BUFFER_LENGTH=32` produces
`rainus_low.bin`. It uses `LPDS=1` and normal RAM retention voltage, explicitly
clearing `RAMLV` left by the preceding low-voltage RAM experiment. RTC setup,
the proven WFE sequence, both input interrupts, RAM batches and cached SD
append position remain in use. Automatic saving is every 32 accepted A0 tips;
A2 saves a partial batch and its existing `,timestamp,` collection marker.

Restricted the temporary RAM-pattern and minimum-two-second A2 clock check
to the no-SD diagnostics. The full logger has normal A2 debounce/flush
behavior and its existing error policy; ordinary tips and automatic writes
keep the LED off, while manual acknowledgments and error groups remain.
The SD socket stays powered. Low-voltage RAM remains no-SD-only; all low-power
STOP options require USB debugging off. The default STOP option remains normal.

Updated Makefile/deploy selection, separate build products and cleanup rules.
All seven supported SD/USB/STOP combinations build at batch length 32, and
invalid combinations are rejected. Host event/debounce, chip-ID and
FAT16/FAT32 append/batch/marker tests passed. Mock deployment selects the
matching binary and forwards build settings; shell syntax and cleanup checks
passed. Symbol inspection confirmed the full SD build excludes temporary
probe state. The new full logger uses **8,916 bytes flash and 1,092 bytes static
RAM**. Its actual build timestamp is **1795853647** for the CSV build column.

The first flash attempt could not initialize the USB ISP programmer and did
not write. After the user repeated BOOT/RST, the programmer successfully wrote
**`rainus_low.bin`** and rebooted the CH32V203. Requested PPK2-only 5 V tests
with the same low-idle card: settled idle, 32-event automatic write and return
to sleep, then three extra tips and an A2 partial flush. Asked for card model,
write charge/duration, CSV rows/collection marker and timestamp spacing across
a known pause. Hardware/card results are pending. A missing card now causes
the normal three-flash mount error; insert with power off and restart.

2026-11-28 — Full low-power STOP logger: Eastbull 4 GB, 173 µA idle and SD writes verified

Using the flashed `rainus_low.bin` (`SD_ENABLED=1 DEBUG_USB=0 STOP_POWER=low
LOG_BUFFER_LENGTH=32`, normal RAM voltage), the user measured an **Eastbull
4 GB** card and verified that the card contains written data:

| Window | Average current | Peak current | Duration | Total charge |
| --- | ---: | ---: | ---: | ---: |
| Settled idle | 173 µA | — | — | — |
| A0 activity | Not reported | Not reported | Not reported | ~10 µC |
| Fresh-card A2 write | 10.3 mA | Not reported | 570 ms | 5.9 mC |
| Later A2 write, after a couple of logs | 10.13 mA | 26 mA | 414 ms | 4.19 mC |

These reports follow the requested PPK2-only 5 V setup; voltage was not
restated in the result. The values in mA are **current**, not power. At 5 V,
the two average write currents correspond to about 51.5 mW and 50.7 mW.
Their current × duration products are 5.871 mC and 4.194 mC, consistent with
the directly reported charges.

The user's earlier Eastbull table row (added earlier the same day) records
232 µA idle. Comparing those separate reports gives a **59 µA (25.4%)**
reduction to 173 µA; the earlier row's complete configuration was not restated.
Compared with the earlier 225 µA Lerdisk/good-card reference, the reduction is
52 µA, matching the 125 → 73 µA no-SD regulator comparison. Card/configuration
differences prevent treating these as an exact isolated regulator measurement.
The 173 µA card-present result is about 100 µA above the regulator-only
empty-slot result of 73 µA; that is card-dependent whole-board draw, not a
separately measured card current.

Both reported writes are **manual A2 operations**, with the number of buffered
tips not specified. A2 also writes a collection marker, and whether the charge
windows include acknowledgment flashes was not specified. Keep the fresh-card
5.9 mC result separate from the later partial-write 4.19 mC result. Neither
replaces a full-batch point in the previous regression. The ~10 µC A0 figure
includes any idle charge in its unspecified selection, so its excess above
baseline cannot yet be calculated.

SD data presence is confirmed. Asked whether current returns to 173 µA without
repeating faults after writing, and whether recorded timestamps advance across
a known pause. Those details, the collection marker and an explicitly measured
full 32-event automatic save are not yet confirmed by this report. Updated the
card table, power notes and README; no firmware change or flash was needed.

Follow-up: the user affirmed the post-write return-to-idle check and normal
timestamp progression, and supplied the full CSV. Parsed **35 sensor records
and one collection marker**, with three fields per row. All sensor rows share
chip ID `CDABF97A0FBCD5E239E339E3` and build timestamp `1795853647`. The
timestamps never decrease; two gaps are **45 seconds** (1795853738 →
1795853783) and **54 seconds** (1795853786 → 1795853840). The last three
sensor timestamps are 1795853840, 1795853843 and 1795853843, followed by the
expected `,1795853847,` collection marker. The count is consistent with one
32-event automatic batch and a three-event manual flush, although the CSV
does not associate individual electrical charge windows with those operations.
Clock progress across idle is supported; clock accuracy/drift is not measured.

Compared with the full logger before this test series, the meaningful operating
change is selecting the MCU's low-power internal regulator while in STOP
(`LPDS=1` instead of `0`). The logger already used STOP/WFE sleep. Normal RAM
retention voltage, RTC crystal/timekeeping, the 8 MHz awake clock, input wake,
SD power, cached append and A2 manual-save behavior remain. The low-voltage RAM
option and temporary no-SD RAM/clock probes are absent from this full build.
The board's external regulator is unchanged. The current binary explicitly
uses 32-event batches; build/deploy defaults remain ten and normal STOP, so
reproduction requires `STOP_POWER=low LOG_BUFFER_LENGTH=32`.

The user noticed apparent bounce and deferred testing with the actual gauge.
Debounce code was not changed by these experiments: it ignores edges within
100 ms of the last accepted closure. Multiple accepted closures can therefore
have the same whole-second CSV timestamp; those repeated values alone do not
prove bounce. No debounce or firmware changes were made for this follow-up.

2026-11-28 — Low-power STOP regulator made the field default

At the user's request, field firmware now defaults to `STOP_POWER=low`:
the MCU's low-power regulator during STOP, with normal RAM retention voltage.
Updated the Makefile, deployment script and source fallback together. Plain
`make -B build` and `./deploy.sh` select `rainus_low.bin`; an explicit
`STOP_POWER=normal` still selects the original regulator setting for comparisons.
Low-voltage RAM remains an explicit no-SD experiment.

The awake USB debug workflow remains `DEBUG_USB=1 ./deploy.sh`. It automatically
defaults to the compatible normal setting and produces `rainus.bin`; explicitly
combining USB debug with a low-power STOP option still reports an error.
No-SD builds inherit the field low-power default, including their diagnostic
RAM/clock checks. Reproducing the old 125 µA no-SD baseline therefore requires
`SD_ENABLED=0 STOP_POWER=normal`, now explicit in the README/power notes.

Automatic batches still default to ten. `LOG_BUFFER_LENGTH=32 ./deploy.sh`
now reproduces the power/batch settings of the current bench-tested board
without a STOP override. The board already runs low-power regulator / normal
RAM at batch 32, so no extra hardware flash was performed for this change.

Validation: built the default field and USB debug modes, both no-SD defaults,
explicit normal-regulator comparisons, low-RAM diagnostic and the current
32-event field configuration. At fixed build timestamp `1795853647`, the new
default with batch 32 is **byte-for-byte identical to the last flashed binary**.
Host event/debounce, chip-ID and FAT16/FAT32 tests passed. Mock deployments
confirmed matching default/override binaries and forwarded settings, invalid
combinations were rejected before programming, and source-fallback, POSIX shell
syntax and cleanup checks passed. README and power notes reflect the new
defaults and preserve commands for the earlier measurements.

2026-11-28 morning — Overnight Rainus/Testus count success; STANDBY logger prepared

The user reported that the overnight Rainus/Testus run logged the expected
number of events on USB-C shore power. Exact counts, duration and build ID were
not given. Testus currently defaults to 5,760 tips plus six collection markers,
but these source defaults are not a substitute for the run's actual counts.
The report supports repeated input capture/SD logging under that power setup;
it is not a battery-current measurement or a STANDBY test.

Prior STANDBY experiments were power-floor programs: 32 µA with no card, RTC,
RAM retention and input wake off; about 1–1.14 mA with the old Gigastone card.
They did not preserve/log events. Added an experimental full logger selected
by `SLEEP_MODE=standby`, with STOP still the field default. It uses the same
WFE/PA0/PA2 external-event wake sequence, retains normal-voltage RAM using
`PWR_CTLR` bit 16 and leaves RTC/SD/batching/A2 behavior enabled. The WCH manual
section 2.4.1 explicitly maps that bit to the full 20 KB on CH32V20x_D6, while
section 2.3.4 documents event wake resuming like STOP rather than resetting.
Dedicated WKUP is disabled to keep the existing pull-up/switch-to-GND wiring.

Two long flashes once at startup make unexpected per-event resets visible.
A 64-byte known RAM pattern is checked after waking; error 6 means a mismatch.
That is not full SRAM coverage. Unlike the earlier no-SD STOP diagnostics,
this full logger has no A2 minimum-clock-spacing test. This first experiment
keeps RAM at normal voltage, excludes awake USB debug, and keeps the SD socket
powered. The no-SD counterpart is available but discards events.

`make -B build SLEEP_MODE=standby LOG_BUFFER_LENGTH=32` produced
`rainus_standby.bin` (9,068 bytes flash, 1,156 bytes static RAM), build timestamp
1795896654. All nine supported STOP/STANDBY/SD/USB configurations build; host
event/debounce, chip-ID and FAT16/FAT32 tests pass. Invalid sleep combinations
are rejected and cleanup removes the new generated products. Deployment selects
separate STANDBY binaries and keeps the default STOP names/settings.

Requested Rainus alone in USB1 bootloader mode, with Testus and PPK2 disconnected.
The first hardware trial will use PPK2-only 5 V and the same card: settled idle,
three spaced tips, A2 partial flush and CSV/marker verification, then a full
automatic batch if successful. Hardware flash and results are pending. Restore
with `SLEEP_MODE=stop LOG_BUFFER_LENGTH=32 ./deploy.sh`. README and power notes
include these commands and the distinction from the earlier 32 µA floor.

2026-11-30 — STANDBY trial restarts on A0; unsuitable for current logger

The user built and flashed using `SLEEP_MODE=standby LOG_BUFFER_LENGTH=32`.
They measured **145 µA idle** and, per apparent non-write A0 activity,
**3.01 mA average / 12.75 mA peak / about 1.75 s / 5.32 mC**. No distinct
power change appeared when 32 inputs had occurred. Card model, supply voltage
and resulting CSV were not supplied with this report.

Asked whether the experimental startup flashes recur; the user confirmed
**two long startup flashes repeat on every A0 closure**. Thus this is a restart,
not the intended wake/resume path. Our startup indication occupies one second;
the rest can include normal RTC/SD setup. ch32fun's reset handler clears `.bss`
before `main()`, including Rainus's batch count and input queue. Enabling RAM
retention does not skip that initialization, so the current design cannot
accumulate a 32-event batch through these resets. The waking edge may also be
lost when startup configures and clears interrupt flags.

The shared reference manual's non-reset event-wake paragraph motivated the
experiment. The CH32V203-specific datasheet (2.5.6) and a WCH-authored CH32V203
STANDBY note instead describe reset on wake, agreeing with the observed startup
sequence. The hardware reset-cause flags were not read, so the exact cause/path
is not isolated. The observed configuration is demonstrably unsuitable for
the current in-RAM logger; this does not prove every STANDBY design impossible.

For matching card/supply conditions, 145 µA vs the prior 173 µA saves only
28 µA idle. The measured activity costs about 5066 µC above its own idle
overlap. At one input per five seconds that implies about **1.16 mA average**
before separate writes, far worse than the functioning STOP logger. Kept the
measurements separate from normal logging/batch-charge fits. The card/setup
comparison remains provisional until restated.

Recommended restoring `SLEEP_MODE=stop LOG_BUFFER_LENGTH=32 ./deploy.sh`.
Marked the STANDBY mode as an unsuccessful experiment in source comments,
README and power table; did not change its behavior or the working STOP
default. A reset-based redesign would need explicit startup, retained state
and wake-event handling. Merely removing the long flashes would hide evidence
and reduce measured charge without fixing logging. No new flash was performed.

2026-11-30 — Confirmed plain deploy selects STOP

At the user's request, checked plain `./deploy.sh` after the failed STANDBY
trial. It already defaulted to STOP; consolidated that choice into one explicit
`sleep_mode=${SLEEP_MODE:-stop}` value used for validation, status output and
the build command. Makefile default remains `SLEEP_MODE=stop`. The standard
field deployment selects `STOP_POWER=low` and flashes `rainus_low.bin`.
STANDBY still requires an explicit override for reproducing the experiment.

Mock deployments passed for unset/empty/default STOP, explicit STOP at batch
32, USB debug and explicitly selected STANDBY; invalid modes fail before
programming. POSIX shell syntax and a Makefile dry run confirmed default
`RAINUS_STANDBY=0` / `RAINUS_STOP_POWER=1`. Updated the README. No hardware
flash was performed; `LOG_BUFFER_LENGTH=32 ./deploy.sh` restores the working
STOP configuration with the bench-tested batch length.

2026-12-01 00:06 PST — Three-D-cell / mineral-oil Rainus + Testus run started

The user started this run at **00:06 Tuesday, December 1, 2026**, recorded in
the session's America/Los_Angeles timezone (**08:06 UTC**). The starting
series-pack voltage was **4.39 V**; whether that reading was under load was not
specified. Both boards were flashed using their default `./deploy.sh`, and
the SD card started clean.

| Item | Reported setup |
| --- | --- |
| Battery pack | Three Duracell D cells in series, taken from a couple of packs |
| Power connection | Pack positive/negative directly to Testus 5V/GND headers; Testus's other 5V/GND headers daisy-chain to Rainus 5V/GND |
| SD card | Eastbull 4 GB |
| Immersion | Cells, Rainus and Testus all submerged in mineral oil |
| Oil | Walgreens laxative mineral oil; exact product/SKU not supplied |
| Rainus firmware defaults | `SD_ENABLED=1`, `DEBUG_USB=0`, `SLEEP_MODE=stop`, `STOP_POWER=low`, **10-event batches** |
| Testus source defaults | 100 ms pulses, five startup flushes, 5,760 tips at nominal five-second intervals, one final flush |

Duracell product line/chemistry, individual cell voltages, prior cell use,
oil SKU/ingredients, container/closure and firmware build IDs were not supplied.
Being from multiple packs does not establish that the cells have different
ages or states of charge. This is a running functional/immersion trial, not
evidence yet of battery/oil compatibility or long-term enclosure performance.

With the checked source defaults and no extra inputs/resets, expect:

- **5,760 sensor rows + six collection markers + one header = 5,767 CSV lines.**
- Five startup markers at nominal 10/12/14/16/18 seconds after Testus starts.
- First tip at nominal **00:06:23 PST**.
- Last tip at nominal **08:06:18 PST**, then the final flush at **08:06:20 PST**.
- At Rainus's default batch size ten, 576 full automatic saves; the final
  A2 request still writes its marker even though the timestamp batch is empty.

These wall-clock predictions assume power-up near the reported start and
Testus's timer running at its nominal rate. Startup offsets and clock drift
can shift completion time. Rainus's RTC can also have a compile-time/power-loss
offset, so the wall-clock start does not independently establish its absolute
timestamp accuracy. Event count, marker count and spacing remain separate checks.

Testus stops generating inputs after its final flush but remains powered with
its completion indication. The battery supplies **both boards**, including
Testus's active waiting and LEDs; do not use this setup's battery lifetime as
Rainus-only field-runtime evidence. The run result, final pack voltage, CSV
counts/timestamps and post-immersion condition are pending. No firmware or test
settings were changed while this run was underway.

2026-12-01 18:35 PST — Battery/oil test checkpoint after two Testus rounds

The user reported **4.33–4.34 V** across the three-D-cell pack after two rounds
of the Testus test. This checkpoint is **18 hours 29 minutes** after the
00:06 PST start (checkpoint UTC: **2026-12-02 02:35**). Relative to the reported
4.39 V start reading, the pack voltage is **50–60 mV lower**.

The setup remains the recorded Duracell series pack, Rainus plus Testus,
Eastbull 4 GB card and Walgreens mineral-oil immersion. Testus consumption has
not been characterized. Load/rest/temperature conditions of the two voltage
measurements, the method of restarting the second round, and uninterrupted
power continuity were not specified. This is a combined-system voltage
checkpoint, not a measured capacity loss or a Rainus-only runtime estimate;
do not extrapolate battery exhaustion linearly from the voltage change.

The user reported two test rounds, not verified CSV counts in this message.
If both complete default sequences were retained in the same initially clean
file without extra inputs, expect **11,520 sensor rows, 12 collection markers
and one header (11,533 lines total)**. Counts/timestamp continuity and post-immersion
condition remain to be checked. This datapoint is useful context for the
battery-powered immersion trial even though it does not isolate either
board's power consumption. No firmware or test settings were changed.

2026-12-01 — SD audit: two complete battery/oil runs; later handling interruption

Read `/Volumes/RAINUS/RAINLOG.TXT` without modifying the card. Preserved a
byte-identical copy at
`ch32v203/experiments/2026-12-battery-oil/rainlog_2026-12-01_a7f9cb10.txt`
(555,761 bytes; SHA-256
`a7f9cb10af0d93f684dcaef92d09b2292c3c9653cd190f32b485be17326a346f`).
All **11,592 physical/CSV lines** parse cleanly with three fields: one header,
**11,572 sensor rows and 19 collection markers**. Every sensor row has factory
ID `CDABF97A0FBCD5E239E339E3` and build timestamp `1796112337`.

| Portion of file | Physical lines (header is line 1) | Sensor rows | Collection markers | Recorded sensor-time range, PST |
| --- | --- | ---: | ---: | --- |
| Complete Testus run 1 | 2–5,767 | **5,760** | **6** | Dec. 1 00:05:59–08:05:55 |
| Complete Testus run 2 | 5,768–11,533 | **5,760** | **6** | Dec. 1 09:49:43–17:49:39 |
| Two later event/marker pairs | 11,534–11,537 | 2 | 2 | Dec. 1 18:28:17 and 18:30:09 |
| Later partial sequence after clock rollback | 11,538–11,592 | 50 | 5 | Clock reports 00:05:59–00:10:04 again |

**Both complete runs match the expected counts exactly.** Run 1 has 5,758
five-second tip intervals and one six-second interval; run 2 has 5,756
five-second intervals, two six-second intervals and one four-second interval.
Neither complete run has a timestamp reversal, zero interval or long gap
within its tip sequence. Each tip sequence spans 28,796 recorded seconds,
versus a nominal 28,795 seconds between 5,760 five-second-spaced tips. This
checks relative timing between the boards, not isolated RTC accuracy against
a trusted wall clock. All five startup markers and the final marker are
present in each complete run.

After the two complete runs, two additional tip/marker pairs appear. The next
five startup markers repeat the initial timestamp range, beginning at
1796112346; the preceding record was 1796178609. The clock therefore moves
back 66,263 seconds at line 11,538. The following 50 tips are exactly five
seconds apart, with no final marker. These extra rows are not missing/extra
events inside either complete controlled sequence.

Asked whether the extra inputs and later power cycle were intentional. The
user said they were not intentional and that **one or both boards may have
been disconnected/reconnected while being handled a few minutes earlier**.
This is consistent with handling-induced inputs and a later RTC reinitialization
after Rainus lost power. An ordinary reset with the RTC still powered should
preserve its time; power loss can cause the implemented build-time fallback.
The precise connection/reset cause was not measured. Keep this handling portion
separate from the two successful controlled runs rather than labelling the
whole trial a failure or claiming an unexplained in-run brownout.

The user also clarified that the voltage was measured **across the pack while
it was still connected to Rainus/Testus**, whereas their earlier measurement
practice was to measure the disconnected pack. Loaded voltage is useful for
checking what the powered system receives. The initial 4.39 V was not explicitly
labelled as loaded/unloaded, and the readings should not be treated as a
load-matched discharge comparison. The 50–60 mV difference can include load
and rest effects as well as discharge; it does not quantify used capacity.
Future comparisons should use the same connection/load conditions.

This is evidence of two successful complete event-count runs on the reported
three-D-cell/mineral-oil setup. Testus current remains unmeasured, isolated RTC
drift and long-term material compatibility are not established, and inspection
results were not supplied. No firmware changes or hardware flash were performed.

2026-12-01 — Separate Seattle outdoor rain-gauge / single-18650 log reviewed

The user supplied another `/Volumes/RAINUS/RAINLOG.TXT`, from a concurrent
outdoor experiment at their Seattle home. This is **a different board/test
from the D-cell/mineral-oil setup**. Rainus and one 18650 were sheltered under
a bucket, with the actual rain gauge on top. The cell was wired directly to
Rainus's **5V and GND**. The user does not recall the exact deployment time;
it was outside for a few days. A power Dupont lead slipped off a pin, ending
power/logging. Battery capacity, protection status, starting/ending voltage,
card model, exact interruption/retrieval time and any inspection findings
were not supplied. This was a drip-shield arrangement, not oil immersion.

Read the card without modifying it and preserved a byte-identical snapshot:
`ch32v203/experiments/2026-11-seattle-outdoor/rainlog_received_2026-12-01_716445c4.txt`
(11,079 bytes; SHA-256
`716445c4562a5434287bda9ae1ca07b44b3d680508ff1a4b4fbe700ec8452e5d`).

| Check | Result |
| --- | --- |
| Header + records | 231 lines: one header and **230 valid sensor rows** |
| Collection markers | None |
| Factory chip ID | `CDAB207B0FBCFCE239E339E3` throughout |
| Build timestamp | `1795571545` — Nov. 24, 2026, **17:52:25 PST** |
| First saved event | `1795571580` — Nov. 24, **17:53:00 PST** |
| Last saved event | `1796071276` — Nov. 30, **12:41:16 PST** |
| Recorded first-to-last span | **5 days, 18 hours, 48 minutes, 16 seconds** |
| Record integrity | Three fields each; no malformed rows, clock rollbacks or duplicate timestamps |
| Shortest saved interval | **27 seconds**; no rapid repeat clusters in this file |
| Batch relationship | 230 is consistent with **23 ten-event batches** |

Daily event counts by recorded PST date:

| Date | Saved sensor rows |
| --- | ---: |
| Nov. 24 | 1 |
| Nov. 25 | 58 |
| Nov. 26 | 103 |
| Nov. 27 | 9 |
| Nov. 28 | 4 |
| Nov. 29 | 19 |
| Nov. 30 | 36 |
| Total | **230** |

These are recorded RTC times, not independently established deployment or
power-loss times. The first saved event is only 35 seconds after the build
timestamp and could include a bench closure; it does not prove that the unit
was already outside then. Likewise, the final saved row need not mark when
the lead disconnected. Dry periods, an unfinished batch and the interruption
all limit what can be inferred from the tail. The build predates the November
28 low-power-regulator default change; exact firmware options were not provided,
so this is not direct field validation of the latest low-power build.

The user suggested losing 1–9 buffered events because the saved count is a
multiple of ten. Under ten-event batching, a disconnect **between completed
writes** can instead leave **zero to nine** pending tips. The multiple alone
does not prove any loss or reveal its size; loss during a write can differ.
There is no independent gauge-event reference count, so missed/extra physical
tips and rainfall depth cannot be established from this file alone. The saved
data shows no rapid duplicate clusters, but does not prove the switch never bounced.

This is useful natural-input/outdoor/battery evidence alongside the controlled
Testus runs. The reported terminating fault was **mechanical power-connector
retention**, not demonstrated battery exhaustion. It highlights power-lead
retention/strain relief as a concrete field-reliability issue. No firmware or
hardware changes were made during this review.

2026-12-06 — Planned December paired-gauge / two-Rainus D-cell oil trial

The user is preparing two Rainus boards with their default `./deploy.sh`,
one shared pack of three series D cells and **no Testus**. Each logger will
connect to its own rain gauge: the large, calibrated, expensive gauge used
with earlier Rainuses, and a small inexpensive gauge that may be uncalibrated
and is easily sourced by the user's friend in China. The outdoor Seattle setup
will use mineral-oil immersion under a bucket, without intended direct water
ingress. The proposed observation window is during December; actual start/end
times and initial loaded/unloaded pack voltages have not yet been supplied.

The user's three goals are to compare the gauges' outputs against historical
Rainus data, characterize D-cell use without Testus, and observe long-term oil
immersion outdoors. This entry is a plan, not a report that deployment has
started or that the checks below were completed.

| Item | Current plan / information still needed |
| --- | --- |
| Rainus defaults checked in source | SD enabled, USB debug off, `SLEEP_MODE=stop`, `STOP_POWER=low`, normal RAM voltage, **ten-event batches** |
| Large reference gauge | Model, actual installed calibration in mm/tip and connected chip ID pending |
| Small gauge | Model, connected chip ID and mm/tip pending |
| Battery | Shared three-D-cell series pack; brand/condition, initial voltages and whether this reuses the earlier pack not restated |
| Storage | Separate SD logs; card models and initial file state not yet restated |
| Oil / shelter | Mineral oil outdoors under a bucket; exact product and which parts are immersed not yet restated |
| Timing | Start/end clock references and actual field window pending |

Asked for the board-ID-to-gauge mapping and the reference gauge's mm/tip or
make/model. The root README links to a Davis AeroCone 6466 as an example of the
earlier sensor, but this does not confirm the actual reference unit or its
installed US/metric calibration; do not assign a numeric multiplier yet.

Suggested protocol, **not yet reported performed**:

1. Label each board/card with its gauge. Before starting, make a known number
   of deliberate tips (for example, 20 at least one second apart) through each
   actual gauge and verify the corresponding count. Separate these bench
   records from the field comparison using a clean file or a start marker.
2. Mount the collection openings level, near each other with comparable
   height/exposure, without mutual shielding or splash/runoff contamination.
   The [Campbell gauge manual, section 7.3](https://s.campbellsci.com/documents/us/manuals/te525.pdf)
   supports the importance of level mounting and unobstructed exposure; it
   does not identify either of this trial's gauges.
3. After applying field power, press A2 on each board and record its actual
   trusted wall-clock time. Repeat at collection before unplugging either
   board. A2 saves the partial batch and a marker; it does not set the RTC.
   These endpoint references help align independently initialized clocks and
   identify drift. Record/flag any subsequent resets or power interruptions.
4. Take unloaded pack voltage **before** starting, then loaded readings with
   both boards powered, recording time, measurement conditions and temperature
   if available. Avoid interrupting power mid-test to get an unloaded reading:
   earlier handling interrupted power, rolled back RTC time and added events.
   Secure/strain-relieve the power leads after the earlier outdoor Dupont loss.
5. At collection, save both partial batches, note wall-clock times and loaded
   voltage, then remove power and inspect/retrieve both cards. Record physical
   changes to connectors, holders, boards and oil. Note freezes/snow/debris or
   changes in gauge position when interpreting the rainfall comparison.

Calibration analysis: compare counts over matched completed storms and the
common overall interval, not individual tip times. If the reference calibration
is `r_ref` mm/tip, estimate:

`r_small = r_ref * N_ref / N_small` mm per small-gauge tip.

Without confirmed `r_ref`, only a relative count factor is available. Look for
changes between light/heavy storms before accepting one constant factor;
[Campbell's calibration discussion](https://www.campbellsci.ca/fc500)
describes rainfall-rate-dependent tipping-bucket spillage errors. This test
primarily compares gauges using the same new logger firmware. It does not
independently establish how accurately older ESP32 Rainus units counted.

Battery analysis: unloaded/loaded **voltage is not charge consumed**. A measured
mAh result needs current integrated over time (`Q = integral(I dt)`); a
representative profile plus event/write counts can instead give an estimate.
The [PPK2 documentation](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/ppk_user_guide_intro.html)
describes current/accumulated-charge measurement. The shared pack now powers
two Rainus loads; their combined use is not a one-logger runtime measurement.
Measurement of actual pack draw is not yet included in the reported plan.

The bucket-sheltered trial can observe oil compatibility/function through
outdoor exposure, but does not test direct rain entry, flooding or cave humidity.
With both loggers in oil, it also lacks a dry control for attributing effects
specifically to immersion. No firmware/configuration was changed for this plan.

2026-12-06 — Paired-gauge Seattle deployment started

The user reports flashing both Rainus boards at **22:56 PST on December 6**
and deploying them outside their Seattle house at approximately **23:35 PST**.
This starts the two-Rainus, shared three-series-D-cell trial planned above;
there is **no Testus** in this deployment. Both boards were described as using
their default `./deploy.sh`: low-power STOP, normal RAM voltage, SD enabled,
USB debug disabled and ten-event automatic batches. The exact per-board build
timestamps and chip IDs will be read from the collected logs later.

| Deployment baseline | Reported value |
| --- | --- |
| Flash time | 2026-12-06 **22:56 PST** / 2026-12-07 **06:56 UTC**; reported to the minute, not an extracted firmware build timestamp |
| Field start | Approximately 2026-12-06 **23:35 PST** / 2026-12-07 **07:35 UTC** |
| Pack voltage, disconnected | **4.33 V** |
| Pack voltage, both Rainuses connected | **4.33 V** |
| Manual-save check | User verified blue flashes from the A2-to-GND connection before deploying; no corresponding SD records reviewed yet |
| Loads | Two Rainus boards, each attached to a separate rain gauge; no Testus |
| Housing | Emptied, cut Mane & Tail shampoo bottle, with the removed top partially heat-fused back to the bottom; **plenty of holes remain** |
| Shelter / location | Housing under a bucket in front of the user's Seattle home |
| Oil fill | Mineral oil was planned; this deployment report does not explicitly confirm the actual fill, product or immersed components. Clarification requested. |

The disconnected and connected readings are identical at the reported
precision. They establish an initial voltage baseline, not remaining capacity,
consumed charge or absence of brief voltage dips during SD writes. Current
battery brand/condition, SD card models, initial file contents, power-harness
layout and exact final power-on times were not restated. In particular, the
previous daisy-chain arrangement and proposed Y wiring are not confirmation
of the harness actually used for this deployment.

Gauge identities, pending post-test association with chip IDs:

| Physical gauge | User-supplied similar product; actual model/calibration not confirmed |
| --- | --- |
| Large bucket sensor | [HOBO/Davis S-RGE-M002 reference](https://www.hobodataloggers.com/products/sensors/s-rge-m002) |
| Small grey sensor | [DFRobot product 2689 reference](https://www.dfrobot.com/product-2689.html) |

These are **similar-product links**, not confirmed model numbers or installed
mm/tip calibrations. Preserve the physical gauge-to-board/card association so
the chip IDs can be assigned after retrieval, as the user intends. No numeric
rainfall conversion factor has been assigned.

The actual deployment time is a wall-clock reference independent of the RTC.
The firmware initializes an unpowered RTC from build time; any interruption
between flashing and field power can therefore leave event times behind the
wall clock. Neither the 22:56 flash report nor the A2 LED check establishes
the clocks' exact offset at the 23:35 deployment. Compare collected build,
event and marker timestamps with these references before aligning the two
rainfall series; no reset or clock offset is asserted from this report alone.

The bottle is a perforated housing under a drip shelter, not a sealed
waterproof enclosure. Keep the original goals separate when reviewing the
results: matched-gauge counts, combined battery-supply behavior and observed
condition of the immersed/exposed hardware once the oil arrangement is
confirmed. This records deployment conditions; no field results or new power
measurements beyond the two voltage readings are available yet.
