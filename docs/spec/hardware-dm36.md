<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# Baofeng DM-36 hardware

## 1. Board

The board marked DM36-C7000-V2.0 uses an HR_C7000, an FD6818B and a 240 × 320 color panel. The owner’s handset reported stock version DM36.NRFB.01.020 and bootloader BFUV36-V1. The programming jack carries the wired host link. USB-C on the battery supplies charging power. [HR_C7000 platform](platform-hrc7000.md)

## 2. Reset and program flash

The application starts at 0x0300C000. The first 48 KiB of the 1 MiB program flash contain the factory bootloader. The linker reserves program flash from 0x030E8000 for the codec slot. A codec-free build boots and can exercise the user interface and debug link.

### 2.1 Codec windows

The NRFB.01.020 codec profile identifies the code and tables by hash. Tables load at 0x18000EFC and end at 0x18003E74. The NRFB.01.015 profile has the same code length, entry points and table addresses. The NRFB.01.026 profile has the same code length and entry points; its tables load at 0x18000F8C and end at 0x18003F04, where the linker script's table window ends. For DMR voice the owner can merge the codec from their matching program-flash backup. The repository contains the placement map and hashes. [Codec placement](codec-placement.md#hr_c7000-radios)

## 3. Wired programming

The programming jack uses UART0 at 115200 baud. Power up on the cable and use the debug link to read the board name and revision. The battery's USB-C socket provides no data link. For the first install, use the supervised boot-ROM stub procedure with verified backups of both flashes. The DM-36 board profile excludes the factory updater. [Board installation instructions](../../boards/dm36/board.toml)

## 4. GPIO

### 4.1 Boot state

The common initialization latches power, disables both PA selects, and mutes the amplifier. The board then applies its reset levels before setting the three final GPIO direction registers. The module enable at PTB16 and keypad backlight at PTB8 stay configured as outputs with their latches low. The board preflash host test exercises initial GPIO values and verifies the resulting levels and directions. [Board initialization](../../boards/dm36/io_init.h)

## 5. Controls

### 5.1 Knobs

The top channel encoder uses PTB7 and PTB6, with two transitions per detent. The separate volume/power knob is a potentiometer on ADC0. The firmware maps its measured taper to the speaker volume steps.

### 5.2 Keys

The keypad shares pins with the display. The two side keys have their own active-low inputs. The board pin definitions give the matrix ordering and GPIO assignments. [Board pins](../../boards/dm36/pins.h)

## 6. Module power

Firmware drives PTB16 low during board initialization to disable the fitted module. The board uses the programming cable for host traffic.

### 6.1 Bluetooth Low Energy programming (open)

The public [FCC filing for 2AJGM-DM36](https://fccid.io/2AJGM-DM36) identifies a shielded ET25SE module on
the photographed board. The filing includes both Low Energy and BR/EDR testing; the user manual describes app
programming. The hardware identification is also recorded in
[#452](https://github.com/RadioFoundry/RadioFoundry/issues/452). The current board initialization holds the
module disabled at PTB16. The enable connection is not proof of the UART routing, module command set, or GATT
service used for programming. Check those on the actual board revision before changing the pin mux or power state.

Field Programmer development has observed a successful BLE connection but repeated failure around 50% of a
codeplug read, with intermittent writes following radio restarts. These are client-side observations only: the
exact firmware build, failed request or address, packet trace and reset cause have not been established in this
record. Do not conclude that the module or firmware is at fault. Repeat the same read over the cable and BLE
with the firmware version, request address and length, bytes received, response latency, disconnect reason and
reset reason recorded. Compare the first failing request rather than the progress percentage.

The proposed implementation depends on the shared Bluetooth service in
[#2026](https://github.com/RadioFoundry/RadioFoundry/pull/2026), including its optional host link. Determine whether
the ET25SE exposes a transparent serial bridge or needs a command-set driver; the module marking alone does not
prove compatibility with an existing dialect. Keep the wiring and supply control in the board port and any
verified reusable module protocol in the shared Bluetooth drivers. Feed the established host link and
[CPS protocol](open-firmware-cps.md), without a second codeplug parser or a second image format.

### 6.2 Bring-up gates for BLE programming

| Stage | Evidence required |
|---|---|
| Hardware | Board and module revisions; confirmed supply, enable polarity, UART RX/TX route, levels, pin mux, baud and startup exchange. Cable remains functional. |
| BLE discovery | Advertising and GATT service/characteristic UUIDs and properties; pairing and authorization behavior; default and negotiated MTU; subscribe to replies before transmitting. |
| Stream | Both directions preserve all bytes across fragmented and coalesced payloads. Measure reliable acknowledged write size, pacing and notification throughput at the minimum MTU and negotiated MTU. Acknowledgment of a GATT write alone does not prove delivery to CPS. |
| Read-only CPS | Request radio identity and a small read first, then read the full codeplug with the existing protocol. Compare byte for byte with a wired read on the same unchanged radio. Check the previous failure point and the last block. |
| Recovery | Exercise disconnect, partial frame, timeout, link disable, and reconnection mid-read. A new session must not receive stale bytes or leave the wired port occupied; verify the watchdog and reset reason. Retry only complete idempotent reads, not unconfirmed mutations. |
| Writes | After read tests pass and with a known-good backup, write a small disposable test change through the established CPS session, read back over both transports, then restore. Exercise interrupted write and cable recovery before full-image writes, and verify channels, zones, contacts and settings. |
| Authorization | Computer link off at boot, explicit owner authorization before CPS access, no access by an unknown peer, no firmware-update or bootloader path exposed over BLE. No Bluetooth PTT or audio as part of this programming-only bring-up. |

Report the measurements with the exact firmware commit and radio revision. Use the existing host tests for the
shared stream, session ownership and CPS framing; add cases for any module-specific parser and failures observed
on the bench. Add hardware-in-the-loop tests only after the port is implemented. Verify both feature-on and
feature-off builds and their flash and RAM usage. The original cable, normal receive, keypad and power-off must work
with the module disabled or absent. Bluetooth programming remains unimplemented until the port is verified.

## 7. Display

The shared ST7789-class display driver drives the 240 × 320 panel over the i8080 bus. Verify the visible edges and backlight on the handset. [Panel reset and initialization](display-st7789.md#reset-and-initialization)

## 8. Radio

The FD6818B provides the RF path for the HR_C7000 baseband. The rated bands are 136–174 and 400–470 MHz. The board's UHF tuning table extends to 480 MHz. Airband, broadcast and extended coverage entries are receive-only. The extended coverage beside the synthesizer's gap follows the RF section start-up finds: 480-628 and 761-880 MHz on set-up A, 480-584 and 740-880 MHz on set-up B ([synthesizer lock](rf-fd6818.md#synthesizer-lock)). These are the DM-32UV's measured edges: the DM-36 has the same FD6818 RF sections, and no DM-36 has been measured. [FD6818 bus timing](rf-fd6818.md#bus-timing)

### 8.3 DMR receive and key-up

The measured UHF receive setting on the owner's handset is FD6818 register 0x48 = 0xB2F8 in DMR mode. The FD6818's AFC is off in DMR (0x73 = 0x6691); FM keeps the power-on word 0x6681. With no signal the AFC follows noise to one of its limits, and which limit changed through a day on the bench. Test calls came from an SDR at -61 dBm, 144 voice frames each. A continuous carrier (a repeater's outbound) decoded alike with the AFC off, at its power-on range and at its widest range (0x4681): no voice frame failed at offsets to ±2 kHz (17 calls with it off). A burst-mode call (30 ms bursts with gaps, as a handheld sends direct) is where the AFC matters, because the gaps pull it back toward the limit it rests at. Resting at one limit, burst-mode calls decoded: in 21 interleaved calls per setting at offsets to ±1.5 kHz the widest range lost 6 frames and the power-on range 37 and 5 openings. Resting at the other, the AFC sat about 2 kHz off through the call and calls lost their opening and 5–36 frames each at every offset, with either range. With the AFC off, burst-mode calls decode the same every time: within about 500 Hz of the receiver's center no frame fails (0–46 bit errors), at 1 kHz 5–37 fail, and that center moved about 650 Hz in an hour as the handset warmed. P25 (2–5 of 270 frames failed) and NXDN (0–1 of 272), continuous carriers, decoded alike with all three settings at offsets to 1 kHz. The board sets the PA drive once at key-up without an initial boost. Absolute output power at each setting requires a wattmeter. The earlier conducted measurements used a build with a software PA drive ceiling. A bench that relies on that ceiling requires the image that implements and reports it.

### 8.4 Airband entry

On set-up B, airband entry writes bandwidth register 0x43 = 0x0048, then 0x47 = 0x6740, 0x4A = 0x5450 and 0x13 = 0x03FF. The sequence preserves volume register 0x48. In FM the gated AF word is 0x6042 when muted and 0x6142 when open.

## 9. Audio and power

### 9.1 Speaker route

PTB15 selects the audio source and PTB14 follows the radio mode. The FD6818 AF output is gated during FM receive. For direct analog speaker audio, FD6818 register 0x48 keeps its low nibble at 1 and advances bits 9–4 from 3 to 63 in increments of 4. All 16 settings produced increasing levels at the modem input in a receive-only bench sweep. When APRS takes that input, the firmware restores the APRS gain map. At step 0 the receive path keeps the speaker amplifier off, including when the APRS listener starts or stops with squelch open. DMR listening volume uses the HR_C7000 line-out gain and preserves the modem input level. A hop from an open FM signal onto a quiet frequency closed the speaker with no noise burst on 4 of 4 hops; the close leaves a 100 ms transient about 16 dB under the audio.

### 9.2 Digital voice audio

Measured on the speaker line at the accessory jack during DMR test calls, with the amplifier on for the whole call. Gaps the decoder plays as silence stay at the recorder's floor (-97 dBFS) at DAC gains from -31 to 0 dB: the FD6818's AF output, which stays on for the modem, adds nothing measurable to the speaker. Noise in a call's gaps and under its speech comes from voice frames that failed. At -16 dB DAC gain, calls with failed frames measured -37 to -60 dBFS in the gaps in 300–3400 Hz and up to -36 dBFS in the 5–7.8 kHz band under speech; calls without (8.3) measured -85 dBFS to the floor in the gaps and -60 dBFS in that band. The amplifier stays on through a call: switching it off in the gaps put a full-scale click on the first word after each gap, 10 dB over the speech peaks. One such click remains at the start of a call, when the amplifier turns on.

### 9.3 ADC connections

ADC0 measures the volume knob and ADC2 measures the battery. This board does not supply a VOX hook. [Platform microphone level](platform-hrc7000.md#microphone-level)

### 9.4 Battery scale

The owner's handset gave 103 ADC counts per volt. Verify the reading against a meter on another handset.

### 9.5 Volume taper

The board uses nine points from sweeps of the volume knob to interpolate its position. The host test checks the FM gain steps and the mute end of the range.

### 9.6 Broadcast receiver

The receiver uses PTA25 and PTA26 for the control bus and an active-low enable on PTA29.

## 10. Data flash

The owner's 16 MiB SPI NOR reported JEDEC ID 85 20 18. Populated stock ranges extended through 0x6E7FFF.

### 10.1 Calibration

The factory calibration is in the page pool below 0xC9000. The owner's handset had one page tagged 2 at 0x78000. A calibration reading from an earlier build is evidence for that handset only.

### 10.3 RadioFoundry storage

The DM-36 uses the [16 MiB data flash layout](platform-hrc7000.md#data-flash-layout). Its open-firmware region ends at 0xE00000. The next MiB stays reserved before the native codeplug at 0xF00000.

## 11. Bring-up checks

Keep complete program- and data-flash backups before installing an image. The owner's integrated build has separate handset results. On this standalone build, check the wired link, display, keypad, both knobs, battery reading and calibration before any RF test. Check FM and DMR receive and transmit with a second receiver, voice with an owner-supplied codec, and power on a meter. [Handset results from the integrated build](https://github.com/RadioFoundry/RadioFoundry/pull/607#issuecomment-6942014561)
