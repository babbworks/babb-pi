#!/bin/sh
# Verify BABB_VENDOR checkout is exactly the D-33 pinned revision.
set -eu
PIN=230f0c0ea7677fdde29ca7a49a419dbf597e6b3e
: "${BABB_VENDOR:?set BABB_VENDOR to vendor mirror checkout}"
HEAD=$(git -C "$BABB_VENDOR" rev-parse HEAD)
[ "$HEAD" = "$PIN" ] || { echo "vendor pin mismatch: $HEAD != $PIN" >&2; exit 1; }
[ -f "$BABB_VENDOR/lib/TFT_eSPI/User_Setups/Setup211_LilyGo_T_QT_Pro_S3.h" ] || { echo "Setup211 missing" >&2; exit 1; }
echo "vendor pin verified $PIN"
