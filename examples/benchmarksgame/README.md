# Benchmarks Game in C and Craft

Ports of the ten [Computer Language Benchmarks Game](https://benchmarksgame-team.pages.debian.net/benchmarksgame/)
programs. The C versions are portable C11 implementations; the Craft versions
reimplement the same algorithms in Craft.

## Layout

- `c/` — C11 implementations
- `craft/` — Craft implementations
- `build.sh` — compile both sets into `build/`
- `test.sh` — compare C and Craft outputs, then time 20 reps of each

Benchmarks: `binarytrees`, `fannkuchredux`, `fasta`, `knucleotide`,
`mandelbrot`, `nbody`, `pidigits`, `regexredux`, `revcomp`, `spectralnorm`.

## Build

```sh
sh examples/benchmarksgame/build.sh
```

The script uses `cc` and `compiler/build/craft` (override with `CC=...` and
`CRAFT=...`). Binaries are written to `build/c/` and `build/craft/`.

## Run

```sh
examples/benchmarksgame/build/c/fannkuchredux 10
examples/benchmarksgame/build/craft/fannkuchredux 10

# stdin benchmarks
examples/benchmarksgame/build/c/fasta 1000 > /tmp/input.fa
examples/benchmarksgame/build/craft/knucleotide < /tmp/input.fa
examples/benchmarksgame/build/craft/regexredux < /tmp/input.fa
examples/benchmarksgame/build/craft/revcomp < /tmp/input.fa

# PBM output
examples/benchmarksgame/build/craft/mandelbrot 200 > /tmp/mandelbrot.pbm
```

## Port notes

- The Craft ports use the Craft standard library (`std/io`, `std/rw`,
  `std/os`, `std/num`, `std/math`, `std/vec`) with no `cinclude`, `extern "C"`,
  raw pointers, or `unsafe` blocks.
- `binarytrees` uses a reusable `Vec` arena instead of per-node `malloc`.
- `knucleotide` counts 1/2-mers with fixed arrays and scans for the five
  requested longer sequences, avoiding a third-party hash table dependency.
- `regexredux` includes a small regex engine for the benchmark's fixed patterns
  (`|`, `*`, `.`, `[...]`, and escaped literals) so both C and Craft versions
  are self-contained.
- `pidigits` includes a base-10^9 big integer implementation in both languages.

## Verify and time

```sh
sh examples/benchmarksgame/test.sh
```

The script checks output parity on small inputs, then runs each C and Craft
binary 20 times and prints average milliseconds and the C/Craft ratio
(> 1 means Craft is faster, < 1 means C is faster). Override
the rep count with `REPS=...` and the timing input sizes with the
`FANNKUCH_N`, `NBODY_N`, `SPECTRAL_N`, `MANDELBROT_N`, `BINARYTREES_N`,
`FASTA_N`, `PIDIGITS_N`, and `REGEX_FASTA_N` environment variables.
