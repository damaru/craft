# std/utf8: UTF-8 validation, decoding, encoding and `char` iteration over `str`

Date: 2026-12-05
Status: Specified-anchor
Tier: 1
Anchor: `spec/memory.md` §4 (normative); `spec/language.md` §4.1 (`char`), §4.4 (`str`), §8.5 (`Iterator`), Q56, Q85
Depends on: `std/error` (`Utf8Err` satisfies `Error`; only `std/error`, not `std/errobj`, Q169)
Replaces: `<wchar.h>` (`mbrtowc`, `mbstowcs`), `<uchar.h>` (`mbrtoc32`, `c32rtomb`) for the UTF-8 encoding; locale-independent

## Purpose and scope

`str(a)` is a raw byte view with a lifetime (`language.md` §4.4, Q56): the language does not check that its bytes are UTF-8. `std/utf8` is where UTF-8 is checked and decoded:

- the checked way to make a non-literal `str` from bytes (`validate`); the unchecked way is the prelude `str.from_bytes`, which is not part of this module (B18);
- validation (`is_valid`), decoding of one code point (`decode`), and iteration over code points (`chars`, an `Iterator`);
- (new) encoding of a `char` to bytes (`encode`, `encode_into`, `len_utf8`) and boundary and counting helpers.

All operations are total over their inputs, allocate nothing, and need no OS. Not in scope: owned text (`String`, `std/str`); other encodings (UTF-16/32, `std/encoding` Candidate); normalisation, grapheme clusters, case mapping, locale (none; ASCII helpers are in `std/str`).

## Import

```
use utf8 = include(std/utf8.sc);
```

The qualifier `utf8` gives `utf8.validate`, `utf8.is_valid`, `utf8.decode`, `utf8.chars`, etc. (the anchor's spellings). Types are `utf8.Utf8Err`, `utf8.Utf8Chars`.

## Types

```
pragma(non_exhaustive)
pub enum Utf8ErrKind { Empty, Truncated, InvalidLead, InvalidContinuation, Overlong, Surrogate, OutOfRange }   // (new)
pub struct Utf8Err { pub at: usize, pub kind: Utf8ErrKind }                                                     // (Q162)
pub struct Utf8Chars(a: lifetime) { /* private: str(a) s; usize pos */ }
```

- `Utf8Err` and `Utf8ErrKind` (Q162, `memory.md` §4): plain value types, `Copy`, `Zeroable` (first variant `Empty`), `Send`, `Sync`, no drop. `Utf8ErrKind` is declared `pragma(non_exhaustive)` (Q173): outside this unit a `match` on it needs a `default` arm (E322), and kinds are only appended (`lib/README.md` Conventions). `at` is the byte offset of the first byte of the ill-formed sequence (for `validate` and `is_valid` this is also the length of the longest valid prefix). `kind`:
  - `Empty`: input has no bytes (only `decode`);
  - `Truncated`: the input ends inside an otherwise valid sequence;
  - `InvalidLead`: the byte cannot start a sequence (`0x80..0xBF`, `0xC0`, `0xC1`, `0xF5..0xFF`);
  - `InvalidContinuation`: a byte that should continue a sequence is not `0x80..0xBF` (or is outside the range allowed after this lead);
  - `Overlong`: `E0` followed by `80..9F`, or `F0` followed by `80..8F`;
  - `Surrogate`: `ED` followed by `A0..BF` (U+D800..U+DFFF);
  - `OutOfRange`: `F4` followed by `90..BF` (above U+10FFFF).
  The ranges are the well-formed UTF-8 byte sequences of Unicode, Table 3-7 (Chapter 3); the set of sequences accepted is exactly the set of encodings of Unicode scalar values, matching the range of `char` (`language.md` §4.1).
- `Utf8Chars(a)`: the iterator of `chars`. A struct of a `str(a)` and a position: `Copy` (all parts `Copy`), `Send` and `Sync` (`str` is both), `Zeroable` (zero is the empty `str` at position 0), covariant in `a`. It borrows `s`, so the source cannot be dropped or mutated while the iterator or an item-derived `str(a)` is live (`str(a)` is a shared borrow, `borrow-checker.md` §10.4). It is not GC-carrying and not an owner.
- **Iterators are `Copy` (B18, L-utf8-2).** `Utf8Chars` is structurally `Copy` (`language.md` §9.8: a struct of `Copy` parts is `Copy` unless it is marked `pragma(no_copy)`, Q184, which iterators are not), so copying duplicates the position and a copy iterates independently. In particular `for c in it { ... }` iterates a **copy** of `it` and leaves `it` unchanged: after the loop, and after a `break`, `it` is where it was before the loop. To resume where a loop stopped, drive the iterator by hand with `it.next()`, which advances `it` itself:

  ```
  var it = utf8.chars(s);
  for c in it { if c == ':' { break; } }      // a copy: `it` still starts at offset 0
  while true {                                 // by hand: advances `it`
      match it.next() { Some(c) => { use(c); } None => { break; } }
  }
  ```
  `for c in ^it` (iterating through `mut`) advances `it` in place (Q185): the prelude satisfies `Iterator(mut(a, I), T)` for every iterator `I` (`satisfy(a, I, T) Iterator(mut(a, I), T) where Iterator(I, T)`, `language.md` §8.5), so the loop drives `it` itself and, after a `break`, `it` is where the loop stopped (`it` must be a `var`). `Utf8Chars` stays `Copy` and is not marked `pragma(no_copy)` (Q184); and it declares no `Iterator(mut(a, Utf8Chars(a)), char)` of its own, which would be E506 by overlap with the prelude's.
- `char`: one Unicode scalar value, lowered to `uint32_t` (`language.md` §4.1). Surrogates and values above `0x10FFFF` cannot be a `char`, so every value returned by this module is a valid `char`.

## Requirements

None declared. Satisfactions provided:

- `satisfy(a: lifetime) Iterator(Utf8Chars(a), char) { const next = Utf8Chars.next; }`: the anchor's `Iterator(Utf8Chars(a), char)` (Q85). Because a type has at most one `Iterator` satisfaction, `for c in utf8.chars(s) { ... }` takes the value as the iterator and `c: char` (`language.md` §8.5).
- `Error(Utf8Err)`: `message` returns a `str(static)` per `kind` (new texts, e.g. `"invalid UTF-8: truncated sequence"`).

## Functions and methods

All functions are free functions of the module. None allocates, none traps on any input (the only checked precondition is `encode_into`'s `requires`), none blocks.

### As anchored (`memory.md` §4), with the B18 changes

`memory.md` §4 lists the B18 names (`utf8.validate`, `str.from_bytes`) and the maximal-subparts rule.

```
pub fn validate(a: lifetime, b: slice(a, u8)) -> Result(str(a), Utf8Err);
pub fn is_valid(s: str) -> bool;
pub fn decode(s: str) -> (char, usize) or Utf8Err;
pub fn chars(a: lifetime, s: str(a)) -> Utf8Chars(a);
```

- `validate(b)`: checks that all of `b` is well-formed UTF-8 and returns the same bytes as `str(a)` with the same lifetime and no copy; otherwise `Err` with the position and kind of the first ill-formed sequence. The result is a shared borrow of the source of `b` (`language.md` §4.4: a non-literal `str` is made only from a borrow). O(n). It is the checked counterpart of the prelude `str.from_bytes(b)`, the **safe** view with no check (`str` has no UTF-8 invariant, Q14; later `decode`/`chars` handle any bytes and `chars` yields U+FFFD), O(1), specified in `str.md`. There is no `from_bytes_unchecked` (B18, L-utf8-1): two names for the two behaviours, `str.from_bytes` (no check) and `utf8.validate` (check), and neither needs `unsafe`.
- `is_valid(s)`: `true` iff all of `s` is well-formed. The empty `str` is valid. Equivalent to `validate` succeeding on `s`'s bytes. O(n).
- `decode(s)`: decodes the first code point. Returns `(c, n)`, with `n` in `1..=4` the number of bytes it occupies, or `Err(Utf8Err { at: 0, kind })`: `Empty` for an empty `s`, otherwise the kind of the first ill-formed sequence. It never reads past the sequence it decodes. O(1).
- `chars(s)`: an iterator over the code points of `s`, in order, starting at offset 0. It does not check `s` in advance; an invalid sequence yields U+FFFD (below) and the iteration continues. O(1) to create.

```
pub fn Utf8Chars(a: lifetime).next(self: ^Utf8Chars(a)) -> Option(char);
```

- `next`: returns `Some(c)` for the next code point, advancing the position by the bytes consumed, or `None` at the end, after which it keeps returning `None`. Each well-formed sequence yields the scalar it encodes. Ill-formed input is replaced by the **substitution of maximal subparts** (Unicode §3.9, "Best Practices for Using U+FFFD", B18, L-utf8-4): exactly one `U+FFFD` per **maximal ill-formed subsequence** (the longest prefix that could begin a well-formed sequence; it consumes at least one byte), and the iterator advances over exactly that subsequence. So `E2 82` followed by `41` yields one U+FFFD then `'A'`, and a lone `80` yields one U+FFFD per byte. Amortised O(1) per item, no allocation.

### (new) Encoding, counting and boundaries

```
pub fn len_utf8(c: char) -> usize;
pub fn encode(c: char) -> ([4]u8, usize);
pub fn encode_into(c: char, dst: ^[]u8) -> usize requires(dst.len >= len_utf8(c));
pub fn is_char_boundary(s: str, i: usize) -> bool;
pub fn char_count(s: str) -> usize;
pub fn Utf8Chars(a: lifetime).as_str(self: &Utf8Chars(a)) -> str(a);
```

- `len_utf8(c)`: `1` for `c <= 0x7F`, `2` up to `0x7FF`, `3` up to `0xFFFF`, `4` otherwise. O(1).
- `encode(c)`: the UTF-8 bytes of `c` and their count; the unused bytes of the array are zero. Total (every `char` is encodable); no buffer to size wrongly. O(1).
- `encode_into(c, dst)`: writes the encoding at the start of `dst` and returns the count. A too-short `dst` is a failed `requires` (trap unless discharged statically, `language.md` §9.9). O(1).
- `is_char_boundary(s, i)`: `true` iff `i <= s.len` and `i == s.len` or the byte at `i` is not a continuation byte (`0x80..0xBF`). Meant for checking a slice index before `s[lo..hi]`; `str` slicing itself is not boundary-checked (`language.md` §4.4). O(1).
- `char_count(s)`: the number of items `chars(s)` yields (invalid sequences count once each). O(n).
- `Utf8Chars.as_str(self)`: the not-yet-consumed rest of the input, same lifetime. O(1).

## Errors

- `Utf8Err { at, kind }`, returned by `validate` and `decode`. It satisfies `Error` (`spec/errors.md` §3) and is a valid `E` for `?` chains; conversion into an application error is a user `ErrFrom(E, Utf8Err)` (`errors.md` §2.2).
- No trap exists except the `requires` of `encode_into`. Invalid input never traps and never produces undefined behaviour.
- Diagnostics raised by misuse: **E001** (mutating or moving a source while a `str(a)` or `Utf8Chars(a)` derived from it is live), **E010** (a function returning a non-literal `str` without tying it to its source), **E300** (`str` where `[]u8` is expected, or the reverse: `validate` takes `slice(a, u8)`, `decode` takes `str`), **E314** (`as` between a byte slice and `str`; `validate` and `str.from_bytes` are the conversions). `for b in s` over a `str` iterates bytes (`language.md` §4.4), not code points; `chars` must be named.

## Safety

- No `unsafe` in the public API. The implementation reads bytes of the view with bounds already established by the length check of each sequence; an out-of-range read is a bug, not UB, since the module performs only bounds-checked accesses (it may use `get_unchecked` after a proven check).
- Invariants relied on: a returned `str(a)` has the same pointer, length and lifetime as the input; every `char` produced is a scalar value; `Utf8Chars.pos` is `<= s.len` and at a sequence start after every `next`.
- `str.from_bytes` can produce possibly non-UTF-8 text as a `str`. No code in the library assumes `str` is UTF-8 except through checked functions of this module, so nothing becomes undefined (`language.md` §4.4).

## C lowering and platform

- Pure C99 integer code over `const uint8_t *` and `size_t`, `uint32_t` for `char`; tuples lower to `struct { uint32_t _0; size_t _1; }` (`language.md` §4.3d). `Utf8Chars` lowers to `{ const uint8_t *ptr; size_t len; size_t pos; }`.
- No locale, no `<wchar.h>`/`<uchar.h>` use (their behaviour is locale- or implementation-defined and `mbrtowc` is not UTF-8 specific). Available on freestanding targets; no allocator, no OS.

## Examples

```
use utf8 = include(std/utf8.sc);

fn count_words_chars(raw: []u8) -> usize or utf8.Utf8Err {
    const s = utf8.validate(raw)?;                 // str tied to raw; checked (str.from_bytes(raw) would not check)
    var n: usize = 0;
    for c in utf8.chars(s) {                       // c: char; U+FFFD never appears after validate
        if c != ' ' { n += 1; }
    }
    return Ok(n);
}

fn first(s: str) -> char {
    const r = utf8.decode(s) or else (_) { return '\u{FFFD}'; };
    return r.0;
}

fn put(dst: ^[]u8, c: char) -> usize {
    return utf8.encode_into(c, dst);               // dst.len >= len_utf8(c) required
}
```

## Open questions

- **L-utf8-1** `from_bytes_unchecked` is safe by anchor (`memory.md` §4: "no UTF-8 check; safe, because §4.4 does not require UTF-8"). The name suggests `unsafe`. Options: keep (as anchored), or rename (`from_bytes_raw`). Anchor governs; recommend keeping it and documenting the asymmetry. **Resolved (B18, library only):** dropped; use the prelude `str.from_bytes` (safe, no check, `str.md`) and `utf8.validate` (checked; the former `utf8.from_bytes`). The anchor `memory.md` §4 (and `language.md` §4.4) still names `utf8.from_bytes` and `utf8.from_bytes_unchecked` and is not changed by this decision.
- **L-utf8-2** `Utf8Chars(a)` is `Copy`, so `const it2 = it;` duplicates an iterator, and `for` over a `var` iterator consumes a copy only when written by value. Options: leave `Copy` (cheap, harmless: it is a view), or make it move-only. Recommend leaving `Copy`. **Resolved (B18, library only):** `Utf8Chars` and the slice iterators are structurally `Copy` (`language.md` §9.8, no opt-out); `for c in it` iterates a copy and leaves `it` unchanged, and resuming is `it.next()` by hand (Types above; `slice.md` Types). `for c in ^it` and a `pragma(no_copy)` opt-out are group C item C29.
- **L-utf8-3** **Resolved (Q162):** `memory.md` §4 lists `utf8.encode`; `encode_into` and `len_utf8` stay (new) here.
- **L-utf8-4** The anchor does not say where U+FFFD replacement ends: "for each invalid sequence" is read here as per maximal ill-formed subsequence (Unicode best practice). A simpler one-byte-per-bad-byte rule is the alternative. Recommend the maximal-subpart rule, as specified. **Resolved (B18, library only):** substitution of maximal subparts (Unicode §3.9): exactly one U+FFFD per maximal ill-formed subsequence (`next` above).
- **L-utf8-5** **Resolved (Q162):** `Utf8Err { at: usize, kind: Utf8ErrKind }` is the anchored shape (`memory.md` §4).
