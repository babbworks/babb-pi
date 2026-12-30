# Observations (OBS)

Owner observations of Babb devices in hand are first-class evidence: dated, with device identity and firmware bundle. Claim labels: owner-confirmed / measured / proposed / explored.

| ID | Date | Claim | Observation |
| --- | --- | --- | --- |
| OBS-001 | 2026-12-27 | owner-confirmed | Counting clock and Babb home screen working well on the T-QT Pro in hand. Owner words: "our little initial babb experience of a counting clock and homescreen with Babb etc is working well, just a very simple beginning but lots more planned." Device DEV-001, bundle REL-001. Display orientation / button behaviour beyond this not yet separately confirmed. |

- OBS-002 (2026-12-29, owner-observed): next-iteration firmware built on tpad from babb-pi feabf8b + vendor mirror pin 230f0c0; host tests 20/21/6 pass; firmware.bin 354885 bytes flash 27.1% RAM 21.6%. Flash blocked: device not enumerating on USB (lsusb no Espressif, repeated plugging); cause unknown (cable/port/device power). Preview journal untouched.

- OBS-003 (2026-12-29, owner-observed): next firmware flashed to T-QT Pro, home screen '00 no anchor --'; smoke gestures WORK/lap/PAUSE/resume/REST/grid/session-end all seemed to work; number-letter grid screen confusing to use, needs rethink (owner). USB enumeration resolved (cause not recorded).

- OBS-004 (2026-12-29 19:59 EST, owner-observed): UI v5 firmware (e5ff809 + stack fix 34638f6) flashed and working on T-QT Pro, but owner reports it clanky and crowded, not the lines-based UI represented in splashsheet scenario-h-plain-v5; splashsheet feels like Apple Watch resolution versus actual 128x128 px on 15.2064 mm active area. Owner words: "it's working but clanky and not the ui represented in our splashsheets, crowded and just different fronm the lines based way, almost as ify you have have miscalculagted what the pixels and resolution on this device is, your splassheet seems a bit more like apple watch". Consequence: splashsheets must render at exact 128x128 budget with TFT_eSPI font metrics; fewer lines per face.
