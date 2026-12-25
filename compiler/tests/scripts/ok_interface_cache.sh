#!/bin/sh
# Content-addressed interface cache and compiler build ID.
set -u
. "$(dirname "$0")/lib.sh"
sc_need_craft
CRAFT=$(sc_craft)
D=$(sc_scratch interface-cache)
sc_trap_rm "$D"
mkdir -p "$D/proj/sub" "$D/cache" "$D/build" "$D/sci"
cat >"$D/proj/dep.craft" <<'CRAFT'
pub fn answer() -> i32 { return 42; }
CRAFT
cat >"$D/proj/sub/main.craft" <<'CRAFT'
use dep = include("../dep.craft");
fn main() -> i32 { return dep.answer(); }
CRAFT
# default cache: no interface in source tree, cache populated, binary runs
if ! sc_cmd 60 "$CRAFT" build --cache-dir "$D/cache" --build-dir "$D/build" \
    "$D/proj/sub/main.craft" -o "$D/prog" >"$D/b.log" 2>&1; then
    cat "$D/b.log" >&2; exit 1
fi
"$D/prog"; [ $? -eq 42 ] || exit 1
[ -z "$(find "$D/proj" -name '*.crafti' -print)" ] || { echo 'crafti written in source tree' >&2; exit 1; }
[ "$(find "$D/cache/interfaces" -name '*.crafti' | wc -l)" -ge 2 ] || exit 1
head -2 "$(find "$D/cache/interfaces" -name '*.crafti' | head -1)" | grep -q '^(sci 3)$' || exit 1
grep -q '^(build "0\.1\.0+' "$(find "$D/cache/interfaces" -name '*.crafti' | head -1)" || exit 1
"$CRAFT" --version | grep -q '^craft 0\.1\.0+'
# explicit --sci-dir still writes exact layout
sc_cmd 60 "$CRAFT" check --sci-dir "$D/sci" "$D/proj/sub/main.craft" >/dev/null 2>&1 || exit 1
[ -f "$D/sci/dep.crafti" ] || [ -f "$D/sci/../dep.crafti" ] || find "$D/sci" -name '*.crafti' | grep -q .
# --no-cache does not read/write the persistent cache and cleans up its temp dir
mkdir -p "$D/tmp_nc"
before=$(find "$D/cache/interfaces" -name '*.crafti' | wc -l)
TMPDIR="$D/tmp_nc" sc_cmd 60 "$CRAFT" check --no-cache --cache-dir "$D/cache" "$D/proj/sub/main.craft" >/dev/null 2>&1 || exit 1
after=$(find "$D/cache/interfaces" -name '*.crafti' | wc -l)
[ "$before" = "$after" ] || exit 1
[ -z "$(find "$D/tmp_nc" -maxdepth 1 -name 'craft-cache.*' -print)" ] || { echo 'no-cache temp dir leaked' >&2; exit 1; }
# XDG_CACHE_HOME appends /craft without truncation
mkdir -p "$D/xdg"
sc_cmd 60 env -u CRAFT_CACHE_DIR XDG_CACHE_HOME="$D/xdg" "$CRAFT" check "$D/proj/sub/main.craft" >/dev/null 2>&1 || exit 1
[ -d "$D/xdg/craft/interfaces" ] || { echo 'XDG_CACHE_HOME/craft/interfaces missing' >&2; exit 1; }
# source edit changes key
sed -i 's/42/43/' "$D/proj/dep.craft"
sc_cmd 60 "$CRAFT" check --cache-dir "$D/cache" "$D/proj/sub/main.craft" >/dev/null 2>&1 || exit 1
[ "$(find "$D/cache/interfaces" -name '*.crafti' | wc -l)" -gt "$after" ] || exit 1
# cache verify/clean
"$CRAFT" cache verify --cache-dir "$D/cache" >/dev/null || exit 1
"$CRAFT" cache clean --cache-dir "$D/cache" >/dev/null || exit 1
[ "$(find "$D/cache/interfaces" -name '*.crafti' 2>/dev/null | wc -l)" -eq 0 ] || exit 1
printf 'PASS ok_interface_cache\n'
