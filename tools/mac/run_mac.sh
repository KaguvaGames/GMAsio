#!/bin/bash
# Build GMAsio (native library + the demo with Igor) on macOS and run the demo, by default its unattended autotest.
#   bash tools/mac/run_mac.sh [seconds=180] [autotest=1]
# Needs: cmake + ninja on PATH (or in ~/tools/bin), Boost headers in BOOST_ROOT (default ~/Github/Asio_boost),
# GameMaker's runtime in /Users/Shared/GameMakerStudio2/Cache/runtimes and someone logged in at the Mac (the game opens
# a window: it is started through `open`, as a GUI app started straight from SSH crashes).
# Output (Igor log, runner log, autotest log + screenshots) in /tmp/gmasio_mac/out.
set -u
SECS="${1:-180}"; AUTOTEST="${2:-1}"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
export PATH="$HOME/tools/bin:$PATH"
BOOST_ROOT="${BOOST_ROOT:-$HOME/Github/Asio_boost}"
SRC="$REPO/source/GMAsio_gml/extensions/GMAsio/source"
WORK=/tmp/gmasio_mac; COPY="$WORK/project"; OUT="$WORK/out"
rm -rf "$WORK/cache" "$WORK/temp" "$WORK/bin" "$OUT"; mkdir -p "$COPY" "$OUT" "$WORK/bin"

echo "native build ..."
( cd "$SRC" && cmake --preset macos-release -DBOOST_ROOT="$BOOST_ROOT" > "$OUT/cmake_configure.log" 2>&1 && cmake --build --preset macos-release > "$OUT/cmake_build.log" 2>&1 )
if [ $? -ne 0 ]; then echo "NATIVE BUILD FAILED"; grep -E "error" "$OUT/cmake_build.log" | head -30; tail -20 "$OUT/cmake_configure.log"; exit 1; fi
DYLIB="$REPO/source/GMAsio_gml/extensions/GMAsio/libGMAsio.dylib"
echo "  $(lipo -archs "$DYLIB")  $(otool -L "$DYLIB" | grep -v -E 'libGMAsio|/usr/lib|/System' | tail -n +2 | wc -l | tr -d ' ') non-system deps"

RT=$(ls -d /Users/Shared/GameMakerStudio2/Cache/runtimes/runtime-* | sort -V | tail -1)
IGOR="$RT/bin/igor/osx/arm64/Igor"
UF=$(dirname "$(ls -t "$HOME/Library/Application Support/GameMakerStudio2"/*/licence.plist | head -1)")
# The project copy without the native build trees (Igor would copy them into the game)
rsync -a --delete --exclude .git --exclude 'source/out' --exclude 'third_party/boost' "$REPO/source/GMAsio_gml/" "$COPY/"
echo "building the demo with $(basename "$RT") ..."
( cd "$WORK" && "$IGOR" -j=8 "--project=$COPY/GMAsio.yyp" --config=Default "--rp=$RT" "--uf=$UF" "--cache=$WORK/cache" \
  "--temp=$WORK/temp" "--of=$WORK/bin/game.ios" "--tf=$WORK/bin/game.zip" -r=VM -- mac PackageZip ) > "$OUT/igor.log" 2>&1
if [ ! -f "$WORK/bin/game.zip" ] && [ ! -f "$WORK/bin/assets/game.ios" ]; then echo "COMPILE FAILED"; grep -iE "error" "$OUT/igor.log" | head -30; tail -20 "$OUT/igor.log"; exit 1; fi
echo "build ok"
# Igor's .app step stops at code signing over SSH (locked keychain). Run the way the IDE does: the YoYo Runner with
# -game on the built assets (game.ios + the extension dylib side by side).
if [ -f "$WORK/bin/game.zip" ]; then ( cd "$WORK/bin" && rm -rf zipx && mkdir zipx && cd zipx && unzip -q ../game.zip ); GAME="$WORK/bin/zipx/assets"; else GAME="$WORK/bin/assets"; fi
ls "$GAME" | grep -i -E "dylib|ios" | sed 's/^/  game: /'
xattr -cr "$GAME"
RUNNER_APP="$RT/mac/YoYo Runner.app"
SAVE="$HOME/Library/Application Support/com.yoyogames.macyoyorunner"
rm -f "$SAVE"/gmasio_autotest_* 2>/dev/null
pkill -f "game $GAME/game.ios" 2>/dev/null; sleep 1
echo "running for up to ${SECS}s (autotest=$AUTOTEST) ..."
open -n -W -a "$RUNNER_APP" --env "GMASIO_AUTOTEST=$([ "$AUTOTEST" = 1 ] && echo 1)" --stdout "$OUT/runner.log" --stderr "$OUT/runner.log" \
  --args -game "$GAME/game.ios" $([ "$AUTOTEST" = 1 ] && echo -asio_autotest) &
OPENPID=$!
T=0
while kill -0 $OPENPID 2>/dev/null && [ $T -lt "$SECS" ]; do sleep 1; T=$((T + 1)); done
if kill -0 $OPENPID 2>/dev/null; then echo "TIMEOUT after ${SECS}s: killing"; screencapture -x "$OUT/timeout_screen.png" 2>/dev/null; pkill -f "game $GAME/game.ios"; fi
wait $OPENPID 2>/dev/null
cp "$SAVE"/gmasio_autotest_* "$OUT/" 2>/dev/null
LATEST_CRASH=$(ls -t "$HOME/Library/Logs/DiagnosticReports/"Mac_Runner* 2>/dev/null | head -1)
if [ -n "$LATEST_CRASH" ] && [ "$(find "$LATEST_CRASH" -newer "$OUT/igor.log" 2>/dev/null)" ]; then echo "CRASH REPORT: $LATEST_CRASH"; cp "$LATEST_CRASH" "$OUT/"; fi
echo "---- runner log (filtered)"; grep -iE "GMAsio|error|fail|dylib|exception|unhandled" "$OUT/runner.log" | grep -v "autotest\] PASS" | head -60
echo "---- autotest log"; cat "$OUT/gmasio_autotest_log.txt" 2>/dev/null || echo "(none)"
echo "---- out: $OUT"
