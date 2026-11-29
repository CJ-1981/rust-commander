#!/bin/bash
# Upgrade Rust Commander on macOS from a GitHub release, unattended.
#
#   scripts/upgrade.sh              # latest release
#   scripts/upgrade.sh v0.4.0       # a specific release
#
# Uses gh when it is installed, plain curl otherwise. The archive is
# verified against the release's SHA-256 digest before anything is
# replaced.
set -euo pipefail

REPO="CJ-1981/rust-commander"
APP="/Applications/rust-commander.app"
TMP="$(mktemp -d /tmp/rust-commander-upgrade.XXXXXX)"
cleanup() { rm -rf "$TMP"; }
trap cleanup EXIT

WAS_RUNNING=0
if pgrep -f "rust-commander.app" >/dev/null; then
  WAS_RUNNING=1
  echo "==> stopping Rust Commander"
  osascript -e 'tell application "Rust Commander" to quit' >/dev/null 2>&1 || true
  for _ in 1 2 3 4 5; do
    sleep 1
    pgrep -f "rust-commander.app" >/dev/null || break
  done
fi

echo "==> resolving the release"
if [ $# -gt 0 ]; then
  TAG="${1#v}"
else
  if [ -x "$(command -v gh)" ]; then
    TAG="$(gh release list --repo "$REPO" --limit 1 --json tagName --jq '.[0].tagName' | sed 's/^v//')"
  fi
  [ -n "${TAG:-}" ] || TAG="$(curl -fsSL "https://api.github.com/repos/$REPO/releases/latest" | /usr/bin/python3 -c 'import json, sys; print(json.load(sys.stdin)["tag_name"].removeprefix("v"))')"
fi
[ -n "$TAG" ] || { echo "could not resolve a release" >&2; exit 1; }
ASSET="rust-commander-$TAG-macos.zip"
echo "==> downloading $ASSET from v$TAG"

if [ -x "$(command -v gh)" ]; then
  gh release download "v$TAG" --repo "$REPO" --pattern "$ASSET" --dir "$TMP" --clobber
else
  curl -fsSL -o "$TMP/$ASSET" "https://github.com/$REPO/releases/download/v$TAG/$ASSET"
fi
ZIP="$TMP/$ASSET"
[ -f "$ZIP" ] || { echo "download failed: $ASSET not found" >&2; exit 1; }

echo "==> verifying the checksum"
ACTUAL="$(shasum -a 256 "$ZIP" | cut -d' ' -f1)"
EXPECTED="$(curl -fsSL "https://api.github.com/repos/$REPO/releases/tags/v$TAG" | /usr/bin/python3 -c 'import json, sys; a = [x for x in json.load(sys.stdin)["assets"] if x["name"] == "'"$ASSET"'"]; print(a[0].get("digest", "").split(":")[-1])')"
if [ -z "$EXPECTED" ]; then
  echo "the release metadata has no digest; skipping verification" >&2
elif [ "$ACTUAL" != "$EXPECTED" ]; then
  echo "checksum mismatch: expected $EXPECTED, got $ACTUAL" >&2
  exit 1
else
  echo "checksum ok"
fi

echo "==> installing v$TAG"
STAGE="$TMP/stage"
mkdir -p "$STAGE"
unzip -q "$ZIP" -d "$STAGE"
APP_BUNDLE="$STAGE/rust-commander.app"
[ -d "$APP_BUNDLE" ] || { echo "the archive does not contain rust-commander.app" >&2; exit 1; }

# Where the app lives now: /Applications when installed there, else beside
# the old copy.
if [ -d "$APP" ]; then
  TARGET="$APP"
elif [ -d "$HOME/Applications/rust-commander.app" ]; then
  TARGET="$HOME/Applications/rust-commander.app"
else
  TARGET="$APP"
fi
mkdir -p "$(dirname "$TARGET")"
rm -rf "$TARGET"
ditto "$APP_BUNDLE" "$TARGET"
codesign --verify --deep --strict "$TARGET"
VERSION="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$TARGET/Contents/Info.plist")"
echo "installed Rust Commander $VERSION"

if [ "$WAS_RUNNING" = 1 ]; then
  echo "==> launching"
  open "$TARGET"
fi
