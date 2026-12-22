#!/bin/sh
# Value-position if and match (language.md §7.7, §8.4): C has no expression
# form for a block, so the emitter hoists the value into a temp declared at the
# statement.  Covers return, const initialiser, assignment, else-if chains and
# match used as a value.
set -u
. "$(dirname "$0")/../scripts/lib.sh"
SCRATCH=$(sc_scratch ifvalue)
sc_trap_rm "$SCRATCH"
sc_need_craft
CRAFT=$(sc_craft)

src="$SCRATCH/v.craft"
cat > "$src" <<'EOF'
use io = cinclude("stdio.h");

fn pick(a: i32, b: i32) -> i32 {
    return if a < b { a } else { b };
}

fn grade(n: i32) -> i32 {
    return if n > 90 { 4 } else if n > 70 { 3 } else if n > 50 { 2 } else { 1 };
}

fn word(n: i32) -> i32 {
    return match n { 1 => 10, 2 => 20, _ => 30 };
}

fn main() -> i32 {
    const lo: i32 = pick(9, 4);
    io.printf("pick=%d\n", lo);
    const g: i32 = grade(75);
    io.printf("grade=%d\n", g);
    const w: i32 = word(2);
    io.printf("word=%d\n", w);
    var acc: i32 = 0;
    acc = if lo < 9 { 100 } else { 200 };
    io.printf("acc=%d\n", acc);
    return if acc == 100 { 0 } else { 1 };
}
EOF

bin="$SCRATCH/v"
if ! sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy "$src" -o "$bin" >/dev/null 2>"$SCRATCH/err"; then
    echo "FAIL ok_if_value: build failed"
    cat "$SCRATCH/err" >&2
    exit 1
fi
echo "PASS ok_if_value: craft build exits 0"

want="pick=4
grade=3
word=20
acc=100"
got=$("$bin")
rc=$?
if [ "$rc" -ne 0 ]; then
    echo "FAIL ok_if_value: program exited $rc"
    exit 1
fi
echo "PASS ok_if_value: program exits 0"

if [ "$got" = "$want" ]; then
    echo "PASS ok_if_value: stdout matches exactly"
else
    echo "FAIL ok_if_value: stdout mismatch"
    printf 'want:\n%s\ngot:\n%s\n' "$want" "$got" >&2
    exit 1
fi
exit 0
