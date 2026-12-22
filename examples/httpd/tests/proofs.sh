#!/bin/sh
# Proof/contract/law report on the pure HTTPD proofs model.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
CRAFT="$ROOT/../../compiler/build/craft"
[ -x "$CRAFT" ] || { echo "FAIL: missing craft" >&2; exit 2; }
TARGET=linux-x86_64
case "$(uname -m)" in aarch64|arm64) TARGET=linux-aarch64 ;; esac
OUT=$("$CRAFT" check --target "$TARGET" --proof-report=text "$ROOT/proofs.craft" 2>&1) || {
    echo "FAIL proofs: craft check failed" >&2
    printf '%s\n' "$OUT" >&2
    exit 1
}
printf '%s\n' "$OUT"
if printf '%s\n' "$OUT" | grep -q 'failed'; then
    echo "FAIL proofs: a theorem/law failed" >&2
    exit 1
fi
for want in 'score_zero_params' 'score_literal_priority' 'parser_head_progress' 'Bound::bounded_0' 'checked at run time'; do
    if ! printf '%s\n' "$OUT" | grep -q "$want"; then
        echo "FAIL proofs: missing report entry '$want'" >&2
        exit 1
    fi
done
echo "PASS proofs: contracts/laws/theorems reported clean"
