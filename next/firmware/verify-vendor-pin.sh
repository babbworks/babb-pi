#!/bin/sh
# Verify BABB_VENDOR checkout is the D-33 pinned revision, optionally
# with only provenance files committed on top.
set -eu
PIN=230f0c0ea7677fdde29ca7a49a419dbf597e6b3e
: "${BABB_VENDOR:?set BABB_VENDOR to vendor mirror checkout}"
git -C "$BABB_VENDOR" merge-base --is-ancestor "$PIN" HEAD || { echo "pin $PIN not ancestor of HEAD" >&2; exit 1; }
CHANGED=$(git -C "$BABB_VENDOR" diff --name-only "$PIN" HEAD | grep -v -E '^(PROVENANCE-README.md|MANIFEST.sha256|TREE-HASH.txt)$' || true)
[ -z "$CHANGED" ] || { echo "vendor tree modified beyond provenance: $CHANGED" >&2; exit 1; }
[ -f "$BABB_VENDOR/lib/TFT_eSPI/User_Setups/Setup211_LilyGo_T_QT_Pro_S3.h" ] || { echo "Setup211 missing" >&2; exit 1; }
echo "vendor pin verified $PIN"
