# PRD: `compiler/src/base`, the support layer of the new compiler (M0 slice)

Status: done (implemented in commit 96188d7). The build and test layout of Requirement 1 is superseded by `compiler-m0-scaffold.md` (M0a task a01: `libcomp.a`, unit tests under `$(B)/unit/`).
Workspace: existing repo; this plan created `compiler/`. C11, GNU make.
Parent plan: `docs/plans/safec-compiler.md` (milestone M0, directory layout, requirement 3)
Purpose: the first concrete slice of M0, and a small trial run for `/execute`. The four modules are independent once their headers exist, so they can be built in parallel.

## Problem

The new compiler has no code yet. Every later stage needs the same four basic services: memory allocation, identifier interning, a source map that turns byte offsets into line and column, and diagnostics with spec codes. Without them, each stage would invent its own. These are the parts of M0 that every other part depends on, and they are small enough to build and test on their own.

## Goal

`compiler/` exists with a Makefile and four modules in `src/base/`: `arena`, `intern`, `srcmap` and `diag`. Each has a unit test, and `make -C compiler test` builds and runs them all with no warnings under `-std=c11 -Wall -Wextra -Wpedantic -Werror`.

## Non-goals

- No lexer, parser or `safec` executable. The `safec` driver is added in M0 stage M0c (`compiler-m0-scaffold.md`); the lexer and parser in M1.
- No `map.c`, `hash.c` or `json.c` from the layout. `diag.c` escapes its own JSON strings.
- No Windows build or CI script yet.
- No code from `experiments/prototype/`.

## Requirements

1. `make -C compiler` builds `build/libbase.a` from `src/base/*.c`. `make -C compiler test` builds every `tests/unit/test_*.c` against it, runs each one, and fails if any of them fails. `make -C compiler clean` removes `build/`.
2. Flags: `-std=c11 -Wall -Wextra -Wpedantic -Werror -g -fsanitize=address,undefined`. The `CC` variable can be overridden.
3. No dependency beyond the C standard library.
4. **Out-of-memory** aborts with a message to stderr through `xmalloc`/`xcalloc`/`xrealloc`. No other function returns NULL because memory ran out.
5. **Arena:** allocations are zero-filled and 16-byte aligned. Blocks grow, so a request larger than the default block size works. `arena_free` releases everything.
6. **Interner:** the same bytes always give the same `Sym`, and different bytes give different `Sym`s. `Sym` 0 is never returned. Strings may contain NUL bytes, because the length is explicit. The text returned is stable for the interner's lifetime and NUL-terminated.
7. **Source map** column rule (`spec/language.md` §15.1, Q153):
   - lines and columns are 1-based;
   - the column is the UTF-8 byte offset within the line, and a tab counts as one byte;
   - lines split at `\n`, and a `\r` directly before `\n` belongs to the terminator, so CRLF and LF text give the same line and column for every non-terminator byte;
   - an offset equal to the file length is valid (end of file);
   - the lookup is a binary search over line starts.
8. **Diagnostics** (`spec/language.md` §15.1–§15.2, `spec/modules-and-tooling.md` §3):
   - codes are printed as `E` plus three digits;
   - output is sorted by file id then offset, stable for equal positions;
   - human form: `path:line:col: error|warning|note: Ennn: message`;
   - `--json` form is one NDJSON object per line: `{"code":"E001","severity":"error","message":"...","span":{"file":"...","line":1,"col":1},"notes":[],"fix":null}`, with `"`, `\`, and control characters below 0x20 escaped (`\n`, `\t`, `\r`, otherwise `\u00xx` with lower-case hex). Valid UTF-8 sequences are copied unchanged; each byte that does not start a valid sequence (invalid lead, overlong, surrogate, above U+10FFFF, truncated) is written as `\ufffd` and scanning continues at the next byte. This is the rule M0's `json_escape` (`compiler-m0-scaffold.md` Requirement 16) takes over unchanged.

## Design / Approach

### Layout

```
compiler/
  Makefile
  src/base/   base.h base.c  arena.h arena.c  intern.h intern.c  srcmap.h srcmap.c  diag.h diag.c
  tests/unit/ harness.h  test_arena.c test_intern.c test_srcmap.c test_diag.c
```

### Headers (fixed here, so the four `.c` files can be written in parallel)

The scaffold task writes all five headers exactly as below, plus `base.c`, `harness.h` and the Makefile. Each module's `.c` file is then its own task.

```c
/* base.h */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
void *xmalloc(size_t n);
void *xcalloc(size_t k, size_t n);
void *xrealloc(void *p, size_t n);

/* arena.h */
typedef struct Arena Arena;
Arena *arena_new(void);                                   /* default block 64 KiB */
void *arena_alloc(Arena *a, size_t n);                    /* zeroed, 16-aligned */
char *arena_strndup(Arena *a, const char *s, size_t n);   /* copies n bytes + NUL */
size_t arena_used(const Arena *a);                        /* bytes handed out, each request rounded up to 16 */
void arena_free(Arena *a);

/* intern.h */
typedef uint32_t Sym;                                     /* 0 = no symbol */
typedef struct Interner Interner;
Interner *intern_new(void);
Sym intern(Interner *in, const char *s, size_t n);
const char *intern_str(const Interner *in, Sym s, size_t *len); /* len may be NULL */
size_t intern_count(const Interner *in);
void intern_free(Interner *in);

/* srcmap.h */
typedef uint32_t FileId;
typedef struct { FileId file; uint32_t off; } Pos;        /* byte offset */
typedef struct { uint32_t line, col; } LineCol;
typedef struct SrcMap SrcMap;
SrcMap *srcmap_new(void);
FileId srcmap_add(SrcMap *m, const char *path, const char *text, size_t len); /* copies both */
const char *srcmap_path(const SrcMap *m, FileId f);
const char *srcmap_text(const SrcMap *m, FileId f, size_t *len);
LineCol srcmap_linecol(const SrcMap *m, Pos p);
void srcmap_free(SrcMap *m);

/* diag.h */
typedef enum { SEV_ERROR, SEV_WARNING, SEV_NOTE } Severity;
typedef struct Diags Diags;
Diags *diags_new(const SrcMap *m);
void diag_add(Diags *d, Severity sev, unsigned code, Pos at, const char *fmt, ...);
size_t diags_count(const Diags *d, Severity sev);
void diags_print(Diags *d, FILE *out, bool json);         /* sorts, then prints */
void diags_free(Diags *d);
```

Each header has an include guard (`SC_BASE_<NAME>_H`), includes `base.h`, and `diag.h` also includes `srcmap.h`.

### Implementation notes

- **`intern.c`:** an open-addressing hash table (FNV-1a, power-of-two capacity, grow at 3/4 load). String bytes live in an `Arena`, and the `Sym` is an index into an entry vector, starting at 1.
- **`srcmap.c`:** for each file, compute the line-start array once in `srcmap_add`. The column is `off - line_start + 1`. Because a `\r` before `\n` is part of the terminator, an offset pointing at that `\r` reports the column it would have in the LF file, which is the same value, so no special case is needed beyond line splitting at `\n`.
- **`diag.c`:** store messages formatted with `vsnprintf` in a growable vector, then sort with `qsort` on `(file, off, seq)`.

### Tests (`tests/unit/harness.h`)

`CHECK(cond)` prints `file:line: CHECK failed: cond` and counts a failure. `CHECK_EQ_STR(a, b)` is the same but compares with `strcmp`. `TEST_MAIN_END()` returns 1 if any check failed, otherwise 0. Every test is a plain `main`. `test_diag.c` prints into a buffer opened with `open_memstream` (POSIX), behind a `_POSIX_C_SOURCE 200809L` define in that test only.

| Test | Covers |
|---|---|
| `test_arena` | alignment of 1000 mixed-size allocations, zero fill, a 1 MiB allocation, `arena_strndup`, `arena_used` grows |
| `test_intern` | same text gives the same Sym; 10,000 distinct strings give distinct Syms and survive growth; an embedded NUL; Sym 0 never returned; `intern_str` round-trips |
| `test_srcmap` | empty file; one line without a final newline; LF and CRLF versions of the same text give equal results at every non-terminator byte; a tab; multi-byte UTF-8 (`é` counts 2); end-of-file offset; two files |
| `test_diag` | sorting across files and offsets; stable order for equal positions; human format; JSON format with escaped quote, backslash, newline and a 0x01 byte; `diags_count` per severity |

### Tasks and parallelism

1. **Scaffold** (alone): Makefile, `base.h`, `base.c`, the four other headers, `harness.h`. Done when `make -C compiler` builds an empty `libbase.a` and `make -C compiler test` exits 0 with no tests.
2. **Code, in parallel:** `arena.c`, `intern.c`, `srcmap.c`, `diag.c`. Each task touches one file. Done when `make -C compiler` compiles cleanly.
3. **Tests, in parallel:** the four `test_*.c` files.
4. Fix, review and review-fix as needed.

## Open questions

None. `open_memstream` makes `test_diag` POSIX-only, which is acceptable until the Windows work in the parent plan.
