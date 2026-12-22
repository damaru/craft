#!/bin/sh
# Build if needed, verify C/Craft output parity, then time 20 reps each.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
OUT="$ROOT/build"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

[ -x "$OUT/c/fannkuchredux" ] || sh "$ROOT/build.sh"

REPS=${REPS:-20}

# Timing inputs. Override these with environment variables if desired.
FANNKUCH_N=${FANNKUCH_N:-10}
NBODY_N=${NBODY_N:-1000000}
SPECTRAL_N=${SPECTRAL_N:-2000}
MANDELBROT_N=${MANDELBROT_N:-2000}
BINARYTREES_N=${BINARYTREES_N:-14}
FASTA_N=${FASTA_N:-500000}
PIDIGITS_N=${PIDIGITS_N:-2000}
REGEX_FASTA_N=${REGEX_FASTA_N:-100000}

run_pair() {
  name=$1
  shift
  "$OUT/c/$name" "$@" > "$TMP/c.out"
  "$OUT/craft/$name" "$@" > "$TMP/craft.out"
  cmp "$TMP/c.out" "$TMP/craft.out"
  echo "ok $name"
}

echo "== correctness (small inputs) =="
run_pair fannkuchredux 8
run_pair nbody 1000
run_pair spectralnorm 50
run_pair mandelbrot 64
run_pair binarytrees 10
run_pair pidigits 100
run_pair fasta 1000

"$OUT/c/fasta" 1000 > "$TMP/input.fa"
"$OUT/c/revcomp" < "$TMP/input.fa" > "$TMP/c.out"
"$OUT/craft/revcomp" < "$TMP/input.fa" > "$TMP/craft.out"
cmp "$TMP/c.out" "$TMP/craft.out"
echo "ok revcomp"

"$OUT/c/knucleotide" < "$TMP/input.fa" > "$TMP/c.out"
"$OUT/craft/knucleotide" < "$TMP/input.fa" > "$TMP/craft.out"
cmp "$TMP/c.out" "$TMP/craft.out"
echo "ok knucleotide"

"$OUT/c/regexredux" < "$TMP/input.fa" > "$TMP/c.out"
"$OUT/craft/regexredux" < "$TMP/input.fa" > "$TMP/craft.out"
cmp "$TMP/c.out" "$TMP/craft.out"
echo "ok regexredux"

echo "all benchmark outputs match"

time_one() {
  exe=$1
  input=$2
  shift 2
  start=$(date +%s%N)
  "$exe" "$@" < "$input" > /dev/null
  end=$(date +%s%N)
  echo $((end - start))
}

bench_pair() {
  name=$1
  input=$2
  shift 2
  c_total=0
  craft_total=0
  i=0
  while [ "$i" -lt "$REPS" ]; do
    ns=$(time_one "$OUT/c/$name" "$input" "$@")
    c_total=$((c_total + ns))
    ns=$(time_one "$OUT/craft/$name" "$input" "$@")
    craft_total=$((craft_total + ns))
    i=$((i + 1))
  done
  awk -v name="$name" -v reps="$REPS" -v c="$c_total" -v k="$craft_total" '
    BEGIN {
      cms = c / reps / 1000000.0
      kms = k / reps / 1000000.0
      ratio = (k > 0) ? c / k : 0
      printf "%-14s %10.2f %10.2f %10.2fx\n", name, cms, kms, ratio
    }'
}

echo
echo "== timing ($REPS reps, average ms) =="
printf "%-14s %10s %10s %10s\n" "benchmark" "C ms" "Craft ms" "C/Craft"
printf "%-14s %10s %10s %10s\n" "--------------" "----------" "----------" "----------"

"$OUT/c/fasta" "$FASTA_N" > "$TMP/input-large.fa"
"$OUT/c/fasta" "$REGEX_FASTA_N" > "$TMP/input-regex.fa"

bench_pair fannkuchredux /dev/null "$FANNKUCH_N"
bench_pair nbody /dev/null "$NBODY_N"
bench_pair spectralnorm /dev/null "$SPECTRAL_N"
bench_pair mandelbrot /dev/null "$MANDELBROT_N"
bench_pair binarytrees /dev/null "$BINARYTREES_N"
bench_pair fasta /dev/null "$FASTA_N"
bench_pair pidigits /dev/null "$PIDIGITS_N"
bench_pair revcomp "$TMP/input-large.fa"
bench_pair knucleotide "$TMP/input-large.fa"
bench_pair regexredux "$TMP/input-regex.fa"

echo
echo "C/Craft > 1 means Craft is faster; < 1 means C is faster."
