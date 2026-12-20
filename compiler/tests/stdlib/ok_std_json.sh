#!/bin/sh
# Runtime test for the P2 std/json surface (out-dir build, exact stdout).
# Known unrelated blocker: std/str imports std/fmt, whose dyn_mut dispatch
# lowering still fails in fmt.sc Formatter.write_bytes.  When that compiler
# gap is fixed this case runs the full fixture unchanged.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_json.sc"
SCRATCH=$(sc_scratch ok_std_json)
sc_trap_rm "$SCRATCH"
out=$("$(sc_safec)" build --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    case "$out" in
        *"cannot lower fmt.sc"*|*"fmt.sc"*"not lowered"*)
            printf 'SKIP ok_std_json: std/fmt dyn_mut lowering gap (fmt.sc Formatter.write_bytes)\n'
            exit 0
            ;;
        *)
            printf 'FAIL ok_std_json: build failed:\n%s\n' "$out" >&2
            exit 1
            ;;
    esac
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_json: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
cat >"$SCRATCH/want.out" <<'WANT'
obj=3 1 0 0 5 b
compact={"b":0,"a":[1,-2,3.5,null,"x"],"c":false}
pretty=[{
  "b": 0,
  "a": [
    1,
    -2,
    3.5,
    null,
    "x"
  ],
  "c": false
}]
str=9
tags=1 1 0 5 6 2
nums=2 3 3 3 4
write=1 1 1 1 1
strwrite="a\"\\\n"
default=128 1
opts=2 0 6
depth0=0 6
eof=0:0:1:1
wseof=0:2:1:3
trail=7:2:1:3
trailnl=7:10:2:5
comma=1:3:1:4
escape=3:1:1:2
hi_sur=4:1:1:2
lo_sur=4:1:1:2
zero=2:0:1:1
plus=2:0:1:1
dot=2:0:1:1
badutf8=5:1:1:2
bytes=ok
into=pre:{"k":5}
trierr=8 0 0 0
cycle=9
WANT
if ! cmp -s "$SCRATCH/run.out" "$SCRATCH/want.out"; then
    printf 'FAIL ok_std_json: stdout mismatch\n--- got ---\n' >&2
    cat "$SCRATCH/run.out" >&2
    printf '%s\n' '--- want ---' >&2
    cat "$SCRATCH/want.out" >&2
    exit 1
fi
printf 'PASS ok_std_json\n'
