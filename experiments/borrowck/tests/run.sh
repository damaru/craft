#!/bin/sh
# usage: tests/run.sh BINARY DIR
# ok_*.sc must exit 0; err_*.sc must exit 1 and report the code in "// expect: EXXX".
bin=$1; dir=$2; fail=0; pass=0
for f in "$dir"/ok_*.sc; do
  if "$bin" "$f" >/tmp/bc.out 2>&1; then pass=$((pass+1)); else echo "FAIL (expected ok): $f"; cat /tmp/bc.out; fail=$((fail+1)); fi
done
for f in "$dir"/err_*.sc; do
  code=$(sed -n 's#^// expect: ##p' "$f")
  "$bin" "$f" >/tmp/bc.out 2>&1; rc=$?
  if [ "$rc" -eq 1 ] && grep -q "error\[$code\]" /tmp/bc.out; then pass=$((pass+1));
  else echo "FAIL (expected $code, rc=$rc): $f"; cat /tmp/bc.out; fail=$((fail+1)); fi
done
echo "passed: $pass failed: $fail"
[ "$fail" -eq 0 ]
