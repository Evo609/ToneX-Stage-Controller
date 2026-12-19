#!/bin/sh
# Publishes the releases of the ToneX Stage Controller on GitHub with the gh tool.
# Usage: tools/publish_releases.sh OWNER/REPO VERSION [APP_VERSION APK_FILE]
# Needs: gh (logged in), the folders release/tonex-ws43b-vVERSION and release/tonex-ws169l-vVERSION
# (the output of uploader/build.py with SHA256SUMS.txt), and RELEASE_NOTES_TONEX*.md from this repository.
set -e
REPO="$1"; VER="$2"
[ -n "$REPO" ] && [ -n "$VER" ] || { echo "usage: $0 OWNER/REPO VERSION [APP_VERSION APK_FILE]"; exit 1; }
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REL="${RELEASE_DIR:-$ROOT/../release}"
gh release create "tonex-ws43b-v$VER" -R "$REPO" --title "ToneX Stage Controller $VER (4.3B)" \
  -F "$ROOT/RELEASE_NOTES_TONEX.md" "$REL/tonex-ws43b-v$VER"/*
gh release create "tonex-ws169l-v$VER" -R "$REPO" --title "ToneX Stage Controller $VER (1.69 inch)" \
  -F "$ROOT/RELEASE_NOTES_TONEX169.md" "$REL/tonex-ws169l-v$VER"/*
if [ -n "$3" ] && [ -f "$4" ]; then
  gh release create "app-v$3" -R "$REPO" --title "ToneX Stage for Android $3" \
    --notes "Android 10 or newer. Needs ToneX Stage Controller firmware 1.1.0 or newer. Not on Google Play: allow installation from this source. SHA-256: $(sha256sum "$4" | cut -d' ' -f1)" "$4"
fi
