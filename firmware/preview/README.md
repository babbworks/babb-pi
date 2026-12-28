# Babb hardware preview

Experimental display, buttons, and device-specific GEN Spec 2 reference-JSON journal. It is not the standardized STREAM wire format or a full GEN Spec 2 kernel. The firmware was compiled and flashed; screen captures were made, but no separate test suite or STREAM conformance check was run. A person confirms Human to create the journal. Profile A and fixed record templates come from the Python reference experiment; the on-device writer does not run the reference validator. Records are stored in a small NVS partition and exportable over USB. When it fills, the clock displays LOG ERROR rather than silently discarding records. Power loss during an interval leaves that interval interrupted; unobserved time is not invented.

Build uses PlatformIO `espressif32@6.12.0` and LilyGO T-QT source at revision `230f0c0ea7677fdde29ca7a49a419dbf597e6b3e`; the temporary local board/library paths are in `platformio.ini`. Left GPIO 0, right GPIO 47, backlight GPIO 10, as in LilyGO's factory example. Display orientation and button behavior require actual hardware confirmation.

`src/babb_bitmap.h` is a 52×62 one-bit conversion of the owner's `~/Downloads/babb.png` (SHA-256 `16cd8f5f9b55197b52236d6687bd608a094ff3a8160392c31c844a6a480741eb`), made with `make_babb_bitmap.py`. The owner's `~/Downloads/2nd-babb.png` supplies an additional form reference.

On Babb, right opens the Bundy card; left opens the clock and right returns home from the card. The card shows a small monochrome Bundy punch-clock drawing without a “VIEWS” heading. In Bundy, left starts or ends the current interval; right switches WORK/BREAK, held right switches WORK/RELATED. Double left returns to Babb, double right to the Bundy card. The clock continues when changing screens. WORK displays primary plus related time; RELATED and BREAK each display their own counters. While stopped, choosing a classification does not create an interval; the next left press starts a distinct interval in the same local journal. The displayed category total remains cumulative.

On the home screen, Babb makes quick, small left/right yaw turns using horizontal foreshortening of the one-bit reference. This is a 2D approximation of a 3D turn, not a 3D model or full spin. Pressing both buttons together toggles a clean Bonjour screen with Babb and “Bonjour!”; pressing both again returns home. The previously proposed bottom-wandering easter egg is not implemented.

The current digital captures are in `../../captures/` (`babb-screen-1.png`, `babb-screen-2.png`, and `babb-bonjour.png`).

The exact binaries from the last successful device flash are preserved in [`artifacts/`](artifacts/README.md). Build intermediates remain excluded.

Once the experimental journal has been created, export it without replacing an existing file:

```sh
/tmp/tqt-recovery-venv/bin/python firmware/preview/export_journal.py ~/main-disk-work/babb-journal.jsonl
```

To capture the rendered 128×128 screen as a GIF, use the temporary environment (which includes pyserial and Pillow):

```sh
/tmp/tqt-recovery-venv/bin/python firmware/preview/capture.py ~/main-disk-work/babb-capture.gif --seconds 5 --fps 4
```

Run from the repository root. A serial `s` requests a frame; its header is followed by raw RGB565 pixels. Capturing can slow the preview while USB transfers a frame; the requested frame rate is a maximum, and the GIF uses measured frame timing. The GIF is a digital capture, not a camera recording.
