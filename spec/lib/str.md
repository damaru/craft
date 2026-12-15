# std/str: owned strings, C strings and `str` helpers

Date: 2026-12-05
Status: Specified-anchor for `String`, `CString`, `CStr(a)`, `NulErr` (`memory.md` §4a); the `str` helpers (search, split, ASCII trimming, ASCII classification) are (new) Candidate extras listed in `spec/stdlib.md` §3
Tier: 2 (needs heap allocation)
Anchor: `spec/memory.md` §4a (normative); `spec/language.md` §4.4, Q129, §7.1 (`Index*`), §8.5 (`IntoIter`); `spec/errors.md` §3; `spec/memory.md` §2a (`Vec(u8)` storage)
Depends on: `std/vec` (`Vec(u8)`), `std/hash` (`Hash`, `StrKey`), `std/utf8` (`Utf8Err`, `encode`), `std/error` (`Error`; not `std/errobj`, which imports this module, Q169), `std/mem` (`AllocErr`), `std/rw` (`Writer`, `IoErr`: `Writer(String)`, Q171), `std/fmt` (`FmtErr`, `Format`: `String.format`)
Replaces: `<string.h>` (`strlen`, `strcmp`, `strchr`, `strstr`, `strcpy`, `memcmp`), `<ctype.h>` (C locale only), manual `char *` buffers

## Purpose and scope

`str(a)` only borrows and is not NUL-terminated (`language.md` §4.4). This module provides:

- `String`: owned, growable bytes (not required to be UTF-8);
- `CString`: owned bytes with no interior NUL and one trailing NUL, for passing to C;
- `CStr(a)`: a borrowed NUL-terminated view, for reading C strings back;
- `NulErr`: the error of building a C string;
- (new) byte-wise operations on `str` (compare, search, ASCII trimming, split, lines, ASCII classification and case) that replace `<string.h>`/`<ctype.h>`.

Not in scope: UTF-8 checking and decoding (`std/utf8`); formatting (`std/fmt`) and number parsing (`std/num`, Q179); locale-dependent behaviour (none: classification is ASCII/C-locale); Unicode case mapping and whitespace (L-str-9); paths (`std/path`).

## Import

```
use text = include(std/str.sc);
```

The qualifier is `text` here and in the examples because `use str = include(std/str.sc);` (the pattern of `lib/README.md`) names the import `str`, which is a prelude name (`language.md` §1.4, §13.1) and shares a namespace with module qualifiers (Q128): L-str-1. Names after the import: `text.String`, `text.CString`, `text.CStr`, `text.NulErr`, `text.Split`, `text.Lines`, `text.Bytes` and the free functions of the helper sections.

## Types

```
pub struct String  { /* private: Vec(u8) */ }
pub struct CString { /* private: Vec(u8) holding bytes then exactly one 0 */ }
pub struct CStr(a: lifetime) { /* private: ptr const c_char p; usize len (excluding the NUL) */ }
pub struct NulErr { pub pos: usize }
pub struct Bytes(a: lifetime) { /* private: slice(a, u8) s; usize pos */ }       // (new)
pub struct Split(a: lifetime) { /* private: str(a) rest; str(a) sep; bool done */ }  // (new)
pub struct Lines(a: lifetime) { /* private: str(a) rest */ }                      // (new)
```

| Property | `String` | `CString` | `CStr(a)` | `NulErr` | `Bytes/Split/Lines(a)` |
|---|---|---|---|---|---|
| Owner | yes | yes | no (a view) | no | no (views) |
| `Copy` | no (copy with `String.from_str(s.as_str())`) | no | yes | yes | yes (new) |
| `Drop` | yes: frees the buffer | yes | no | no | no |
| `Zeroable` | no (`Drop`) | no | no (zero is a null pointer without a NUL) (new) | yes | yes (new) |
| `Send` / `Sync` | yes, as `Vec(u8)` (`concurrency.md` §3) | yes (anchor) | yes (new, `unsafe satisfy`, read-only bytes) | yes | yes |
| GC-carrying | no | no | no | no | no |
| Lifetime variance | n/a | n/a | covariant in `a` | n/a | covariant in `a` |

- `String` does not require its bytes to be UTF-8, like `str`; `std/utf8` checks and decodes (`memory.md` §4a).
- The buffer comes from explicit allocation (`language.md` §11.2); `String` is built on `Vec(u8)` and follows its storage and drop rules (`memory.md` §2a). `u8` is not GC-carrying, so the buffer is never in traced storage.
- A `CString` always owns at least the one NUL byte; its logical length excludes it. A `CString` has no interior NUL.
- `CStr(a)` is laid out as a pointer and a length (`memory.md` §4a), is `Copy`, and may not outlive the buffer it views.
- C layout: `String` lowers to `{ uint8_t *ptr; size_t len; size_t cap; }` (the layout of `Vec(u8)`, not guaranteed); `CStr` to `{ const char *p; size_t len; }`.

## Requirements

None declared. Satisfactions provided:

- `Drop(String)`, `Drop(CString)`.
- `Error(NulErr)` (`spec/errors.md` §3): `message` returns the literal `"string contains an interior NUL byte"`.
- `IndexRef(String, usize, u8)` (anchor): `has(self, i)` is `i < len`; `get_ref(a, self, i)` is `ref(a, u8)`. `s[i]` in shared-place context.
- (new) `Index(String, usize, u8)`: value-context `s[i]` needs `Index` (`language.md` §7.1), which the anchor does not list; `get` returns the byte. Out-of-range is the `requires(has(...))` trap. No `IndexMut`/`IndexSet`: bytes are changed by `push_*`/`clear`/`truncate` (L-str-5).
- `satisfy(a: lifetime) IntoIter(ref(a, String), Bytes(a))` and `satisfy(a: lifetime) Iterator(Bytes(a), u8)`: `for b in &s` yields each byte as `u8` by value, "over its bytes as `[]u8` does" (`memory.md` §4a, `language.md` §8.5). There is no `IntoIter` for `String` by value (new).
- `satisfy(a: lifetime) Iterator(Split(a), str(a))` and `Iterator(Lines(a), str(a))` (new).
- (new) `unsafe satisfy(a: lifetime) Send(CStr(a)) { }` and `Sync(CStr(a))`.
- (new, Q139) `AsStr(String) { const as_str = String.as_str; }`: `s[lo..hi]` is `String.as_str(&s)[lo..hi]` of type `str(a)` (`language.md` §4.3). `String` satisfies no `AsSlice` (bytes through the explicit `s.as_bytes()[lo..hi]`). `satisfy AsSlice(CString, u8) { const as_slice = CString.as_bytes; }` and `satisfy(a: lifetime) AsSlice(CStr(a), u8)`: the bytes without the NUL; neither is `AsStr` (their `as_str()` is fallible, see below).
- (new, Q140) `PartialEq`, `Eq`, `PartialOrd`, `Ord` for `String`, by delegation to `str` (bytewise: `equals(a, b)` is `equal(a.as_str(), b.as_str())`; order is `compare`), so `==`, `<` on `String` operands work through borrows (`language.md` §7.1). `Hash(String)` (hashes `as_str()`, the owner/view invariant of `hash.md`) and `StrKey(String)` (`law ... by test(sample(n))`, because `String` needs a drop) are written here, since `std/str` imports `std/hash` (Q156). (new) `satisfy fmt.Format(String) { const fmt = String.fmt; }` is written here too (place 2: `String` is declared here; `std/fmt` is Tier 1 and cannot import `std/str`): `pub fn String.fmt(self: &String, f: ^fmt.Formatter(_)) -> Result(void, fmt.FmtErr)` runs the `Format(str(a))` satisfaction of `std/fmt` on `self.as_str()`, so `Display` and `Debug` render a `String` as the `str` it views (this is what `io.println(name)` of a `String` relies on, `io.md` §6.1; L-str-6).

## Functions and methods

### String (anchor, `memory.md` §4a)

```
pub fn String.new() -> String;
pub fn String.from_str(s: str) -> String;
pub fn String.from_bytes(b: []u8) -> String;
pub fn String.as_str(a: lifetime, self: ref(a, String)) -> str(a);
pub fn String.as_bytes(a: lifetime, self: ref(a, String)) -> slice(a, u8);
pub fn String.len(self: &String) -> usize;
pub fn String.push_str(self: ^String, s: str);
pub fn String.push_byte(self: ^String, b: u8);
pub fn String.clear(self: ^String);
pub fn String.to_cstring(self: &String) -> CString or NulErr;
```

- `new`: an empty string; allocates nothing (new, as `Vec.new`). O(1).
- `from_str(s)`, `from_bytes(b)`: copy the bytes into a fresh buffer. Allocate (a failure traps, `language.md` §11.2); O(n).
- `as_str`, `as_bytes`: a shared borrow of the buffer for `a`. O(1), no allocation. While the borrow is live, `push_str`, `push_byte`, `clear` (all need `^s`) are **E001**, so growth can never leave a dangling `str`. Consequently `s.push_str(s.as_str())` is rejected; copy first.
- `len`: the byte length. O(1).
- `push_str`, `push_byte`: append, growing the buffer when needed (amortised O(1) per byte; growth factor unspecified). An allocation failure traps. `push_str` of an empty `str` is a no-op.
- `clear`: sets the length to 0; the capacity is kept. O(1).
- `to_cstring`: copies the bytes and appends a NUL; `Err(NulErr { pos })` where `pos` is the index of the first 0 byte. Allocates; O(n).

(new) Further `String` operations:

```
pub fn String.with_capacity(cap: usize) -> String;
pub fn String.capacity(self: &String) -> usize;
pub fn String.reserve(self: ^String, extra: usize);
pub fn String.is_empty(self: &String) -> bool;
pub fn String.push_char(self: ^String, c: char);
pub fn String.truncate(self: ^String, n: usize);
pub fn String.clone(self: &String) -> String;
pub fn String.from_utf8(b: []u8) -> String or Utf8Err;
pub fn String.from_utf8_lossy(b: []u8) -> String;
pub fn String.from_vec(v: Vec(u8)) -> String;
pub fn String.into_bytes(self: String) -> Vec(u8);
pub fn String.into_cstring(self: String) -> CString or NulErr;
pub fn String.try_reserve(self: ^String, extra: usize) -> void or AllocErr;         // (new) mem.AllocErr, L-str-8
pub fn String.try_push_str(self: ^String, s: str) -> void or AllocErr;              // (new)
pub fn String.try_from_str(s: str) -> String or AllocErr;                           // (new)
pub fn String.format(T: type, v: &T) -> String where Format(T);                     // (new) fmt into a fresh String, traps on out-of-memory
pub fn String.try_format(T: type, v: &T) -> String or FmtErr where Format(T);       // (new) Sink(IoErr OutOfMemory) on out-of-memory
pub fn String.write_bytes(self: mut(String), b: []u8) -> usize or IoErr;            // (new, Q171) the Writer operation
pub fn String.flush_bytes(self: mut(String)) -> void or IoErr;                      // (new, Q171) no-op
satisfy Writer(String) { const write = String.write_bytes; const flush = String.flush_bytes; }   // (new, Q171)
```

- `with_capacity`, `reserve`: allocate (trap on failure). `capacity`: current buffer size in bytes. `is_empty`: `len == 0`.
- `push_char(c)`: appends the 1 to 4 byte UTF-8 encoding of `c` (`utf8.encode`). Amortised O(1).
- `truncate(n)`: shortens to `n` bytes; no effect when `n >= len`. It may cut a code point; the type does not require UTF-8.
- `clone`: a copy of the bytes (the explicit copy of a non-`Copy` type). O(n), allocates.
- `from_utf8(b)`: copies `b` after `utf8.is_valid`; `Err(Utf8Err)` otherwise. `from_utf8_lossy(b)`: copies `b`, replacing each maximal ill-formed subsequence by U+FFFD (the `utf8.chars` rule). O(n).
- `from_vec`, `into_bytes`: move the buffer between `String` and `Vec(u8)` with no copy and no allocation (the anchor builds `String` on `Vec(u8)`). O(1).
- `into_cstring`: consumes the string; appends the NUL in place (may reallocate); `Err(NulErr)` on an interior 0 (the `String` is then dropped; use `to_cstring` to keep it). O(n).
- `try_reserve`, `try_push_str`, `try_from_str`: the non-trapping forms of `reserve`, `push_str`, `from_str`; on `Err(AllocErr)` the string is unchanged (`try_push_str`) or not created. `AllocErr` is `std/mem`'s (resolved L-str-8); they are `Vec(u8).try_reserve` plus the copy.
- `format(v)`: runs `fmt.format_len` then `fmt.write` into a `String` of exactly that capacity (no regrowth), returning the text; `try_format` returns `Err(FmtErr.Sink(e))` with `e.kind == OutOfMemory` instead of trapping when the allocation fails. `Writer(String)` (`std/rw`'s requirement, written here by `rules.md` H.3 place 2, Q171) appends `b` and returns `b.len`; an allocation failure is `Err(IoErr { kind: OutOfMemory })` rather than a trap; `flush` is a no-op. So `fmt.write(^s, &x)` and `rw.write_all` append to an existing string. These are the helpers L-fmt-2 asked of this module; `Format(String)` (above) prints a `String` as its `as_str()`.

### CString (anchor)

```
pub fn CString.from_str(s: str) -> CString or NulErr;
pub fn CString.from_bytes(b: []u8) -> CString or NulErr;
pub fn CString.as_ptr(a: lifetime, self: ref(a, CString)) -> ptr const c_char;
pub fn CString.as_str(a: lifetime, self: ref(a, CString)) -> Result(str(a), Utf8Err);
pub fn CString.into_string(self: CString) -> String;
```

- `from_str`, `from_bytes`: copy the bytes and append one NUL; `Err(NulErr { pos })` with the index of the first interior 0. Allocate; O(n).
- `as_ptr`: a pointer to the first byte, valid for the borrow `a`. Safe to call: the result carries the loan of `self` (`borrow-checker.md` §10.6), so the `CString` stays alive and unmodified. Passing it to a foreign function is the usual `unsafe` call (`language.md` §13.3); using it after `a` ends is undefined, as for any raw pointer. O(1).
- `as_str`: the bytes without the NUL, checked as UTF-8: `Err(Utf8Err)` when they are not (a C string need not be text); O(n) for the check. A library decision of Q139: `CString` and `CStr` satisfy `AsSlice(_, u8)` (the bytes without the NUL, so `c[lo..hi]` is a byte range) but not `AsStr`, because an infallible `str` view would hide the validity check; `String` satisfies `AsStr` only.
- `into_string`: drops the NUL and returns the buffer as a `String`, no copy. O(1).

(new):

```
pub fn CString.from_string(s: String) -> CString or NulErr;
pub fn CString.len(self: &CString) -> usize;
pub fn CString.as_bytes(a: lifetime, self: ref(a, CString)) -> slice(a, u8);
pub fn CString.as_bytes_with_nul(a: lifetime, self: ref(a, CString)) -> slice(a, u8);
```

`from_string` is `String.into_cstring`. `len` excludes the NUL. `as_bytes_with_nul` includes it.

### CStr(a) (anchor)

```
pub comptime fn cstr(s: str) -> CStr(static);   // module-level compile-time function: text.cstr("hello") (Q161); replaces CStr.from_lit
pub unsafe fn CStr.from_ptr(a: lifetime, p: ptr const c_char) -> CStr(a);
pub fn CStr(a: lifetime).as_ptr(self: CStr(a)) -> ptr const c_char;
pub fn CStr(a: lifetime).as_str(self: CStr(a)) -> Result(str(a), Utf8Err);
pub fn CStr(a: lifetime).to_string(self: CStr(a)) -> String;
```

- `cstr(s)` (Q161): a compile-time function over any compile-time `str` (a literal, a raw string, or a `const` of type `str(static)`) that converts it without allocation. It emits its own static `const uint8_t` array with exactly one trailing NUL and yields the `CStr(static)` over it, so it does not depend on the NUL of a literal and a sub-string such as `"abc"[0..2]` is also fine at compile time. An interior NUL is rejected at compile time with E601 naming the byte offset (there is no `NulErr` result). It is a `comptime fn` at module level of `std/str` (the grammar has no `comptime fn Type.name`), so it is called through the import alias, `text.cstr("hello")`. `CStr.from_lit` is removed.
- `from_ptr(p)`: scans for the NUL (O(len)) and views the bytes. `unsafe`: the caller asserts that `p` points at a NUL-terminated buffer that stays valid and unmodified for `a` (a conversion from a raw pointer to a borrow, `language.md` §12.3). This is how `argv` elements and `getenv` results become `str(a)`.
- `as_ptr`: the pointer. `as_str`: the bytes without the NUL as `Result(str(a), Utf8Err)` (UTF-8 checked; see `CString.as_str`). `to_string`: copies into a `String`. Allocates; O(n).

(new):

```
pub fn CStr.from_bytes_with_nul(a: lifetime, b: slice(a, u8)) -> CStr(a) or NulErr;
pub fn CStr(a: lifetime).len(self: CStr(a)) -> usize;
pub fn CStr(a: lifetime).as_bytes(self: CStr(a)) -> slice(a, u8);
pub fn CStr(a: lifetime).to_cstring(self: CStr(a)) -> CString;
```

`from_bytes_with_nul` is safe: it requires `b` to end with exactly one 0 and contain no other; otherwise `Err(NulErr { pos })`, with `pos` the first interior 0, or `b.len` when the terminator is missing. O(n). `len` is O(1) (stored). `as_bytes` is the bytes without the NUL (the body of `AsSlice(CStr(a), u8)`), O(1). `to_cstring` copies.

**Receiver rule.** `CStr(a)` is a `Copy` borrowed view like `str`, so every `CStr` method takes `self: CStr(a)` by value (no `ref`, no `mut`), and the result lifetime is the view's own `a`, not a fresh borrow of the receiver. `CString` is an owner, so its methods take the receiver by meaning: `as_ptr`, `as_str`, `as_bytes`, `as_bytes_with_nul` and `len` take `ref`, `into_string` takes it by value.

### (new) Byte-wise helpers on `str`

Free functions of the module; all treat `str` as bytes (no UTF-8 assumption), allocate nothing, and never trap unless a `requires` is stated. They are the contents comparison that `language.md` §4.4 (Q35) assigns to the library. The names avoid `eq`/`equals` (`generics.md` §4, Q93).

```
pub fn equal(a: str, b: str) -> bool;
pub fn compare(a: str, b: str) -> i32;
pub fn starts_with(s: str, prefix: str) -> bool;
pub fn ends_with(s: str, suffix: str) -> bool;
pub fn find(s: str, needle: str) -> Option(usize);
pub fn rfind(s: str, needle: str) -> Option(usize);
pub fn find_byte(s: str, b: u8) -> Option(usize);
pub fn contains(s: str, needle: str) -> bool;
pub fn strip_prefix(a: lifetime, s: str(a), prefix: str) -> Option(str(a));
pub fn strip_suffix(a: lifetime, s: str(a), suffix: str) -> Option(str(a));
pub fn trim_ascii(a: lifetime, s: str(a)) -> str(a);
pub fn trim_ascii_start(a: lifetime, s: str(a)) -> str(a);
pub fn trim_ascii_end(a: lifetime, s: str(a)) -> str(a);
pub fn split_once(a: lifetime, s: str(a), sep: str) -> Option((str(a), str(a))) requires(sep.len > 0);
pub fn split(a: lifetime, s: str(a), sep: str(a)) -> Split(a) requires(sep.len > 0);
pub fn lines(a: lifetime, s: str(a)) -> Lines(a);
pub fn join(parts: []str, sep: str) -> String;
```

- `equal`: same length and bytes. `compare`: bytewise unsigned lexicographic order, `-1`, `0` or `1` (a shorter prefix sorts first). O(min(len)).
- `starts_with`/`ends_with`: the empty prefix/suffix is always a match. `find`: byte offset of the first occurrence; the empty `needle` matches at `Some(0)`; `rfind`: the last; `contains` is true exactly when `find` returns `Some`. Worst case O(n·m), no allocation (a faster algorithm is allowed). `find_byte`: O(n).
- `strip_prefix`/`strip_suffix`: the remainder as `str(a)` on a match, else `None`.
- `trim_ascii*`: remove ASCII whitespace (space, `\t`, `\n`, `\v`, `\f`, `\r`, the C-locale `isspace` set) from the start (`trim_ascii_start`), the end (`trim_ascii_end`) or both (`trim_ascii`); result is a sub-view of the same lifetime. Unicode whitespace is not trimmed (L-str-9). The names say ASCII (B18): a Unicode-aware `trim` would trim more bytes, so the unprefixed names `trim`, `trim_start` and `trim_end` are left free for a future `std/unicode`, which then only adds names.
- `split_once`: the parts before and after the first `sep`, without it; `None` if absent.
- `split`: a lazy iterator over the pieces between occurrences of a non-empty `sep`, in order, including empty pieces (so `"a,,b"` gives `a`, ``, `b`, and a trailing separator gives a final empty piece). `Split.next(self: ^Split(a)) -> Option(str(a))`. `lines`: pieces separated by `\n`, each with one trailing `\r` removed, and no final empty piece after a terminating `\n`. Both are O(1) to create, O(piece) per `next`, no allocation.
- `join`: concatenates `parts` with `sep` into a new `String`. Allocates once (capacity computed up front); O(total).
- `str.from_bytes(a: lifetime, b: slice(a, u8)) -> str(a)` (B18): the safe view of bytes as text, a prelude associated function of the type constructor `str` (so it is not a function of this module and needs no import). It does no UTF-8 check, because `str` has no UTF-8 invariant (`language.md` §4.4, Q14, Q56); same pointer, length and lifetime, O(1), no copy. The checked form is `utf8.validate` (`utf8.md`). It replaces `utf8.from_bytes_unchecked`.

```
pub fn Split(a: lifetime).next(self: ^Split(a)) -> Option(str(a));
pub fn Lines(a: lifetime).next(self: ^Lines(a)) -> Option(str(a));
pub fn Bytes(a: lifetime).next(self: ^Bytes(a)) -> Option(u8);
```

### (new) ASCII classification and case (C locale)

```
pub fn is_ascii(b: u8) -> bool;          pub fn str_is_ascii(s: str) -> bool;
pub fn is_ascii_alpha(b: u8) -> bool;    pub fn is_ascii_digit(b: u8) -> bool;
pub fn is_ascii_alnum(b: u8) -> bool;    pub fn is_ascii_hexdigit(b: u8) -> bool;
pub fn is_ascii_upper(b: u8) -> bool;    pub fn is_ascii_lower(b: u8) -> bool;
pub fn is_ascii_space(b: u8) -> bool;    pub fn is_ascii_punct(b: u8) -> bool;
pub fn is_ascii_control(b: u8) -> bool;  pub fn is_ascii_print(b: u8) -> bool;
pub fn is_ascii_graph(b: u8) -> bool;
pub fn to_ascii_lower(b: u8) -> u8;      pub fn to_ascii_upper(b: u8) -> u8;
pub fn equal_ascii_nocase(a: str, b: str) -> bool;
pub fn ascii_lower(s: str) -> String;    pub fn ascii_upper(s: str) -> String;
```

- The predicates are those of `<ctype.h>` in the C locale, defined on all 256 byte values (`false` above `0x7F`), with no locale dependence and no `EOF` special case. `is_ascii_space` is the `isspace` set; `is_ascii_print` is `0x20..0x7E`; `is_ascii_graph` is `0x21..0x7E`.
- `to_ascii_lower/upper` change only `A..Z` / `a..z`. `equal_ascii_nocase` compares by lowering ASCII letters only. `ascii_lower`/`ascii_upper` allocate a new `String` (O(n)). All other bytes pass through unchanged.

## Errors

- `NulErr { pos: usize }` (anchor): the index of the first interior NUL (or `b.len` for a missing terminator in `from_bytes_with_nul`, new). A plain struct, `Copy`, satisfies `Error`; usable as `E` in `T or NulErr` and with `?` through a user `ErrFrom`.
- `Utf8Err` (`std/utf8`) from `String.from_utf8`.
- Traps (`language.md` §14.4): allocation failure in any allocating operation; a failed `requires` (`sep.len > 0`, an out-of-range `s[i]` on a `String`). The `try_*` allocation variants return `AllocErr` (`std/mem`, L-str-8).
- Diagnostics raised by misuse: **E001** (growth or clear while an `as_str`/`as_bytes` borrow is live, or `s.push_str(s.as_str())`), **E002** (use of a `String` after a consuming `into_*` or move), **E010** (a function returning `str(a)` not tied to its source), **E505** (`StrKey` or `Hash` used for a type without the satisfaction), **E601** (interior NUL in the argument of `cstr`, naming the byte offset; a non-compile-time argument is E308), **E400** (`CStr.from_ptr`, or use of an `as_ptr` result, outside `unsafe`).

## Safety

- `unsafe` surface: `CStr.from_ptr` (public); internally the `Vec(u8)` reinterpretation as `str`/`slice`, the NUL handling in `CString`, and the `unsafe satisfy Send/Sync(CStr(a))`.
- Invariants relied on by the safe API: (1) a `CString`'s buffer is `len` non-zero bytes followed by exactly one 0, always; (2) a `CStr(a)`'s pointer addresses `len` bytes followed by a 0, valid for `a` (established by `cstr`, `from_bytes_with_nul`, views derived from `CString.as_ptr`, or the caller's assertion in `from_ptr`); (3) the `str`/`slice` views returned by `String` borrow its buffer, so mutation and growth are E001 while they are live; (4) lengths never exceed the buffer, so safe indexing is bounds-checked.
- The `Send`/`Sync` claim for `CStr(a)` rests on the bytes being immutable for `a` (the borrow of the owning `CString` or the `from_ptr` contract).

## C lowering and platform

- `String`/`CString` use `Vec(u8)` storage: `calloc`/`realloc`-style growth through the allocation layer and `free` (`language.md` §11.2); never traced storage. Copies use `memcpy`; search is plain C99 loops or `memchr`/`memcmp`; `from_ptr` uses `strlen`. `CString.as_ptr` is the buffer pointer; a `CStr` literal points into the literal's static array.
- `cstr("...")` lowers to a static `const uint8_t` array with one trailing NUL and the pointer and `len` over it, no allocation.
- Hosted or freestanding: needs an allocator for `String`/`CString`; `CStr`, `Bytes`, `Split`, `Lines` and the helper functions need none, but the module as a whole is Tier 2. No locale is consulted.

## Examples

```
use text = include(std/str.sc);

unsafe fn puts(s: ptr const c_char) -> c_int;

fn greet(name: str) -> void or text.NulErr {
    var s = text.String.from_str("hello, ");
    s.push_str(name);
    s.push_byte('!' as u8);
    const c = s.to_cstring()?;                 // copies, appends NUL; NulErr if a byte is 0
    unsafe { puts(c.as_ptr()); }               // pointer valid while c is live
    return Ok();
}

fn parse_kv(line: str) -> Option((str, str)) {
    const (k, v) = text.split_once(line, "=")?;
    return Some((text.trim_ascii(k), text.trim_ascii(v)));
}

fn words(s: str) -> usize {
    var n: usize = 0;
    for w in text.split(s, " ") {
        if w.len > 0 { n += 1; }
    }
    return n;
}

fn lit() -> text.CStr(static) {
    return text.cstr("hello");                  // no allocation; interior NUL would be E601
}
```

## Open questions

- **L-str-1** **Resolved (group C):** import alias `text`. Import alias: the README pattern `use str = include(std/str.sc)` makes `str` a module qualifier, but `str` is a prelude type name that no item may take (`language.md` §13.1, E209) and qualifiers share the namespace (Q128). Options: document the alias `text`/`s`; or reserve the file name `std/str.sc` with a different recommended alias. Recommend `text`.
- **L-str-2** **Resolved (Q161):** `CStr.from_lit` is replaced by the compile-time function `cstr` of `std/str` (called `text.cstr("...")`), which emits its own NUL-terminated static array for any compile-time `str` and rejects an interior NUL with E601; `from_bytes_with_nul` covers run-time bytes.
- **L-str-3** **Resolved (Q162):** uniform forms: methods are written `fn CStr(a: lifetime).as_ptr(self: CStr(a))` (by value, `CStr(a)` is `Copy`), the associated function is `CStr.from_ptr(...)`.
- **L-str-4** **Resolved (Q140):** the prelude operations take `ref(T)` operands and `String` satisfies `PartialEq`/`Eq`/`PartialOrd`/`Ord` by delegation to `str`; `equal`/`compare` remain as plain functions on `str`.
- **L-str-5** **Resolved (Q162):** `Index(String, usize, u8)` sits next to `IndexRef`; `AsStr` governs only `s[lo..hi]`; no `IndexMut`/`IndexSet` on `String` in v1.
- **L-str-6** `Hash(String)` and `Format(String)`. **Resolved (Q156, Q163; consistency pass for `Format`):** `Hash(String)` is written in `std/str` (which imports `std/hash`; Tier 1 `std/hash` imports nothing above it) by delegation to `str` (streaming form, Q175: it writes the length as a `u64` and then the bytes, exactly as `Hash(str)` does, so the byte log of a `String` equals that of its `as_str()`), with `StrKey(String)` (Q163). `Format(String)` is written here as well (by delegation to `Format(str)`; `fmt.md` provides `Format` for `str(a)` but cannot see `String`), as is `Writer(String)` (Q171, was `FmtSink(String)`): both need the head type.
- **L-str-7** Import cycle: `std/str` depends on `std/error` (`Error(NulErr)`), while `ErrObj` in `std/error` owned a `String` (`errors.md` §3). **Resolved (Q169):** `ErrObj` moved to the Tier 2 module `std/errobj` (`errobj.md`), which imports `std/str`; `std/error` imports nothing beyond the prelude and `std/str` imports only `std/error`, so there is no cycle (`error` <- `fmt` <- `str` <- `errobj`).
- **L-str-8** Resolved in consistency pass: `AllocErr` is `std/mem`'s (`mem.md`); `try_reserve`, `try_push_str`, `try_from_str` are added above as (new). **Resolved (Q170):** `AllocErr` is a library type `{ size: usize }` in the Tier 1 `std/mem`.
- **L-str-9** Unicode-aware helpers (whitespace, case mapping, `char` classification, normalisation) are not provided; they need Unicode tables. Decide whether they belong in a future `std/unicode` or `std/utf8`. **Resolved (B18, library only):** deferred to v2 (group C item C28: tables, case mapping, normalisation); meanwhile every text function whose meaning would change under Unicode carries `ascii` in its name (`trim_ascii`, `trim_ascii_start`, `trim_ascii_end`, `ascii_lower`, `ascii_upper`, `equal_ascii_nocase`, `is_ascii_*`, `to_ascii_*`), so a future `std/unicode` only adds names; the other names of this module (`equal`, `compare`, `find`, `split`, `lines`, `join`) are bytewise by definition and do not change meaning. There are no prelude `char` methods to rename.
- **L-str-10** Number parsing (`atoi`/`strtol` replacements) has no home: `std/fmt` covers writing (and `String.format` is here since the consistency pass); parsing is unassigned. (`std/cli`'s `FromArg` integer rules have their own parser, which is evidence for a shared `parse_int`.) **Resolved (Q179):** `std/num` (Tier 1) has `parse_int`, `parse_int_radix`, `parse_f64`, `parse_f32` and `ParseErr` (`num.md` 6.2, 6.3); `std/cli` uses them.
