#!/bin/sh
# D7 independence check + smoke/reject corpus for standalone C99 `judge`.
set -eu

DIR=$(cd "$(dirname "$0")/../.." && pwd)
JUDGE="$DIR/build/judge"

# 1. Independence check: no judge file may include anything from src/
if grep -rn '#include.*src/' "$DIR/judge/"; then
    echo "FAIL: judge/ includes compiler/src/" >&2
    exit 1
fi

# 2. Line budget check (< 2000 lines of C99)
LINES=$(cat "$DIR"/judge/*.c "$DIR"/judge/*.h | wc -l)
if [ "$LINES" -ge 2000 ]; then
    echo "FAIL: judge/ exceeds 2000-line budget ($LINES lines)" >&2
    exit 1
fi
echo "OK   judge independence & line budget ($LINES lines)"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

# 3. Valid proof: count_down_zero by induction
cat > "$TMP/ok_count_down.core" <<'EOF'
(core 1
  (target (usize 64) (isize 64) (cshort 16) (cint 32) (clong 64) (clonglong 64) (ptr 64))
  (tests (seed 0x5afec0de5afec0de) (maxlen 16))
  (prelude (sha256 0000000000000000000000000000000000000000000000000000000000000000) (entries 0))
  (fn count_down (tparams) (params (n u32 val)) (ret u32)
    (body (if (prim eq bool (var n) (lit u32 0))
              (return (lit u32 0))
              (return (call count_down () (prim sub u32 (var n) (lit u32 1)))))))
  (law count_down_zero (mode proof) (tparams) (params (n u32))
    (prop (eq u32 (call count_down () (var n)) (lit u32 0)))
    (proof (match (var n)
      (arm (plit (lit u32 0))
           (refl (eq u32 (call count_down () (lit u32 0)) (lit u32 0))))
      (arm _
           (ih count_down_zero (prim sub u32 (var n) (lit u32 1))))))
    (claims)))
EOF

OUT=$("$JUDGE" "$TMP/ok_count_down.core")
echo "$OUT" | grep -q "law count_down_zero: ok"
echo "$OUT" | grep -q "ALL PROOFS CHECK"
echo "$OUT" | grep -q "requires discharges: main checker only"
echo "OK   judge accepts valid count_down_zero.core"

# 4. Reject corpus: wrong refl equation
cat > "$TMP/bad_refl.core" <<'EOF'
(core 1
  (law bad_eq (mode proof) (tparams) (params)
    (prop (eq u32 (lit u32 1) (lit u32 0)))
    (proof (refl (eq u32 (lit u32 1) (lit u32 0))))
    (claims)))
EOF
if "$JUDGE" "$TMP/bad_refl.core" >/dev/null 2>&1; then
    echo "FAIL: judge accepted bad_refl.core" >&2
    exit 1
fi
echo "OK   judge rejects bad_refl.core"

# 5. Reject corpus: non-smaller induction call
cat > "$TMP/bad_ih.core" <<'EOF'
(core 1
  (fn count_down (tparams) (params (n u32 val)) (ret u32)
    (body (return (lit u32 0))))
  (law bad_ind (mode proof) (tparams) (params (n u32))
    (prop (eq u32 (call count_down () (var n)) (lit u32 0)))
    (proof (ih bad_ind (var n)))
    (claims)))
EOF
if "$JUDGE" "$TMP/bad_ih.core" >/dev/null 2>&1; then
    echo "FAIL: judge accepted bad_ih.core" >&2
    exit 1
fi
echo "OK   judge rejects bad_ih.core"

# 6. Reject corpus: open todo()
cat > "$TMP/open_todo.core" <<'EOF'
(core 1
  (law open_law (mode proof) (tparams) (params)
    (prop (eq u32 (lit u32 0) (lit u32 0)))
    (proof (todo))
    (claims)))
EOF
if "$JUDGE" "$TMP/open_todo.core" >/dev/null 2>&1; then
    echo "FAIL: judge accepted open_todo.core" >&2
    exit 1
fi
echo "OK   judge rejects open_todo.core"
