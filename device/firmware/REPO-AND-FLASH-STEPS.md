# Mirror repo creation, push, build, flash — exact steps

No repo created/pushed yet; Morgen watches for pushes (D-33).

1. Morgen creates empty private repo under babbworks (suggested name
   vendor-lilygo-t-qt) — or authorizes Muse creation while watching.
2. Push mirror-clone contents at 230f0c0 plus PROVENANCE-README.md,
   MANIFEST.sha256, TREE-HASH.txt; verify head read-back equals pin.
3. Clone mirror locally; export BABB_VENDOR=<clone path>.
4. sh firmware/verify-vendor-pin.sh  (must print verified)
5. cd firmware && pio run -e t-qt-pro   (needs PlatformIO toolchain;
   not on Muse VM — build on Morgen machine or install toolchain)
6. pio run -e t-qt-pro -t upload --upload-port <port>
7. Smoke: home/today framing, 8 gestures, REST regular vs BREAK,
   PAUSE suspend/resume, lap; capture screen; OBS/REL register rows.
8. Preview journal untouched: partitions.csv keeps stock nvs offset;
   journal lives in raw `babbjrn` partition (former spiffs region).
   Verify preview used stock partition table before first flash.
9. After upload, serial STATUS should print JOURNAL ok=1; EXPORT
   streams JSONL + EXPORT-END line; FORMAT-JOURNAL CONFIRM erases
   journal partition only (clean start). Docs/06 has the design.
