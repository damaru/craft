# std/encoding: hex, Base64, percent-encoding and fixed-width integer bytes

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (freestanding)
Anchor: none (byte and slice rules: `spec/language.md` §4.1, §4.3, §4.4)
Depends on: `std/error` (the `Error` requirement)
Replaces: no C99 facility; the `htons`/`ntohl` family of POSIX `<arpa/inet.h>` for byte order

## Purpose and scope

`std/encoding` converts between bytes and the text encodings that systems code meets everywhere, and between integers and their little- or big-endian byte forms:
- **Hex** (RFC 4648 §8, Base16), lower or upper case output.
- **Base64** (RFC 4648 §4 standard alphabet and §5 URL-safe alphabet), with or without `=` padding.
- **Percent-encoding** (RFC 3986 §2.1) for URI components, and the `application/x-www-form-urlencoded` variant.
- **Fixed-width integer bytes**: `u16`, `u32`, `u64` to and from `[N]u8` and slices, little or big endian, independent of the target's byte order and alignment, plus byte swaps.

Every operation works between caller-provided buffers: nothing allocates, so it is usable on freestanding targets. A function that produces text or bytes writes into an exclusive slice `^[]u8` and returns the count written; each has a `*_len` function that tells the caller how large that buffer must be, so allocating wrappers (`String`, `Vec(u8)`) can be built in Tier 2 without changes here.

Not here: JSON string escaping (`std/json`), UTF-8 (`std/utf8`), Base32, Ascii85, quoted-printable, MIME and PEM line wrapping (the decoders reject whitespace), variable-length integers (LEB128, varint), IEEE float byte forms (use `std/math`'s `to_bits` with `put_u64_le`), 128-bit integers, streaming encoders, and any use for secret data (the decoders are not constant time).

## Import

```
use enc = include(std/encoding.sc);
```

Everything is qualified: `enc.hex_encode(...)`, `enc.EncodingErr`. There are no sub-modules, so the names carry the encoding as a prefix (`hex_`, `base64_`, `percent_`, and the type and direction for integers); L-encoding-1.

## Types

```
pub enum EncodingErr {
    OutOfSpace, InvalidLength, InvalidChar(usize), InvalidPadding, NonCanonical, InvalidEscape(usize),
}

pub struct Base64Cfg { pub url_safe: bool, pub pad: bool }

pub enum PercentSet { Unreserved, Path, Query, Form }
```

- **`EncodingErr`**: a payload enum. `Copy`, `Zeroable` (zero is `OutOfSpace`), `Send`, `Sync`, not an owner, no allocation. The `usize` payloads are the **zero-based byte index in the input** of the first offending byte (`InvalidChar` for hex and Base64, `InvalidEscape` for the `%` of a bad percent escape). Satisfies `Error` (`std/error`); C layout is the usual tagged-union struct (`spec/language.md` §4.3b). Meaning:
  - `OutOfSpace`: the destination slice is shorter than the result.
  - `InvalidLength`: the input length is impossible for the encoding (odd hex length; Base64 length with remainder 1, or a padded Base64 text whose length is not a multiple of 4).
  - `InvalidChar(i)`: byte `i` is not a valid character for the encoding (including whitespace, and `=` where padding is not allowed).
  - `InvalidPadding`: `=` is misplaced, more than two, or missing/present against `cfg.pad`.
  - `NonCanonical`: a Base64 text whose unused trailing bits are not zero (a second text for the same bytes).
  - `InvalidEscape(i)`: a `%` at index `i` not followed by two hexadecimal digits.
- **`Base64Cfg`**: `Copy`, `Zeroable` (zero is standard alphabet, no padding), `Send`, `Sync`. Three constants are provided: `BASE64_STD` (`+` `/`, padded: RFC 4648 §4), `BASE64_URL` (`-` `_`, padded) and `BASE64_URL_NOPAD` (`-` `_`, no padding: the usual JWT/URL form).
- **`PercentSet`**: a plain enum, `Copy`, `Zeroable`, `Send`, `Sync`. It selects which bytes stay literal when encoding, defined with the RFC 3986 classes (unreserved = letters, digits and `-` `.` `_` `~`; sub-delims = `!` `$` `&` `'` `(` `)` `*` `+` `,` `;` `=`):
  - `Unreserved`: only the unreserved bytes stay literal (the safe choice for one URI component, like `encodeURIComponent` without `!*'()`);
  - `Path`: unreserved, sub-delims, `:`, `@` and `/` stay literal (a path segment sequence);
  - `Query`: the `Path` set plus `?`;
  - `Form`: letters, digits and `*` `-` `.` `_` stay literal, a space becomes `+`, every other byte is escaped (`application/x-www-form-urlencoded`).

## Requirements

None declared. `satisfy Error(EncodingErr)` is provided (`message` returns `"destination too small"`, `"invalid length"`, `"invalid character"`, `"invalid padding"`, `"non-canonical encoding"`, `"invalid percent escape"` as `str(static)`).

## Functions

Common rules for the encoders and decoders (`hex_`, `base64_`, `percent_`):
- **Destination.** `dst: ^[]u8` is an exclusive view; it may be longer than needed. On `Ok(n)`, bytes `dst[0..n]` hold the result and bytes from `n` on are untouched. On `Err(_)` **no byte of `dst` has been modified**: the functions validate the input and the capacity before writing (a second pass), so a failed call leaves no partial output. Source and destination cannot alias (a shared and an exclusive borrow of one place are E001).
- **Output is bytes, or a `str` for the `*_str` forms.** Encoders write ASCII bytes. The result is valid UTF-8. `hex_encode`, `base64_encode` and `percent_encode` return the count written and the caller may view `dst[0..n]` as text with `str.from_bytes` (the safe, unchecked view; always valid for ASCII, B18); `hex_encode_str`, `base64_encode_str` and `percent_encode_str` (L-encoding-4) encode into `dst: slice_mut(a, u8)` and return the `str(a)` over the written prefix directly (as `fmt.format_to_str` does), with the same capacity and no-partial-output rules. Decoders take `str` (text), which is a byte view and need not be UTF-8 (`spec/language.md` §4.4); they read it as bytes.
- **Complexity.** Time O(n) in the input, a constant number of passes; no allocation; no recursion; stack O(1). Not cancellation points.
- **Errors, not traps.** Malformed input and a short destination are results. The only traps are the ones of every operation: an out-of-range index in the module itself, which does not occur for valid arguments.

### Hex

```
pub fn hex_encoded_len(n: usize) -> Option(usize)
pub fn hex_decoded_len(n: usize) -> usize
pub fn hex_encode(src: []u8, dst: ^[]u8, upper: bool) -> Result(usize, EncodingErr)
pub fn hex_decode(src: str, dst: ^[]u8) -> Result(usize, EncodingErr)
pub fn hex_digit(c: u8) -> Option(u8)
pub fn hex_encode_str(a: lifetime, src: []u8, dst: slice_mut(a, u8), upper: bool) -> Result(str(a), EncodingErr)   // (new, L-encoding-4)
```

- `hex_encode_str` is `hex_encode` into `dst` that returns, instead of the count, a `str(a)` over the written prefix `dst[0..n]`, like `fmt.format_to_str`. The result borrows `dst` for `a`; the same errors and the same no-partial-output rule as `hex_encode`.
- `hex_encoded_len(n)` is `Some(2 * n)`, or `None` when that overflows `usize`. `hex_decoded_len(n)` is `n / 2` (the exact length when `n` is even).
- `hex_encode` writes two digits per input byte, high nibble first: `0-9` then `a-f` (`A-F` when `upper`). `Err(OutOfSpace)` when `dst.len < 2 * src.len` (or that product overflows). Empty `src` gives `Ok(0)`.
- `hex_decode` accepts digits of either case and nothing else: no `0x`, no whitespace, no separators. `Err(InvalidLength)` for odd length (checked first), `Err(InvalidChar(i))` for the first non-digit, `Err(OutOfSpace)` when `dst.len < src.len / 2`. Empty `src` gives `Ok(0)`.
- `hex_digit(c)` is the value 0 to 15 of the ASCII digit `c`, or `None`.

### Base64

```
pub const BASE64_STD: Base64Cfg = Base64Cfg { url_safe: false, pad: true };
pub const BASE64_URL: Base64Cfg = Base64Cfg { url_safe: true, pad: true };
pub const BASE64_URL_NOPAD: Base64Cfg = Base64Cfg { url_safe: true, pad: false };

pub fn base64_encoded_len(n: usize, cfg: Base64Cfg) -> Option(usize)
pub fn base64_decoded_max_len(n: usize) -> usize
pub fn base64_encode(src: []u8, dst: ^[]u8, cfg: Base64Cfg) -> Result(usize, EncodingErr)
pub fn base64_decode(src: str, dst: ^[]u8, cfg: Base64Cfg) -> Result(usize, EncodingErr)
pub fn base64_encode_str(a: lifetime, src: []u8, dst: slice_mut(a, u8), cfg: Base64Cfg) -> Result(str(a), EncodingErr)   // (new, L-encoding-4)
```

- `base64_encode_str` is `base64_encode` into `dst` returning a `str(a)` over the written prefix (see `hex_encode_str`).
- Alphabets: `A-Z a-z 0-9` then `+ /` (standard) or `- _` (URL-safe); padding byte `=`.
- `base64_encoded_len(n, cfg)`: with padding `4 * ceil(n / 3)`; without, `ceil(4 * n / 3)` (that is `4 * (n / 3)` plus 0, 2 or 3 for a remainder of 0, 1, 2); `None` on `usize` overflow.
- `base64_decoded_max_len(n)`: an upper bound on the decoded size of an `n`-byte text, `(n / 4) * 3 + ((n % 4) * 3) / 4`, valid for both padded and unpadded input and never overflowing.
- `base64_encode`: groups of 3 bytes become 4 characters; a final group of 1 or 2 bytes becomes 2 or 3 characters, followed by `==` or `=` when `cfg.pad`. `Err(OutOfSpace)` when `dst` is shorter than `base64_encoded_len` (or the length overflows). Empty `src` gives `Ok(0)`.
- `base64_decode` is strict, so every byte string has exactly one accepted text for a given `cfg`:
  - `cfg.pad`: the length must be a multiple of 4 (`InvalidLength` otherwise); `=` may appear only as the last one or two characters of the final group, `==` after 2 data characters or `=` after 3 (`InvalidPadding` otherwise); with `!cfg.pad` the text must contain no `=` (an `=` is `InvalidChar`), and a length with remainder 1 mod 4 is `InvalidLength`;
  - characters outside the selected alphabet (the other alphabet's `+ /` versus `- _`, whitespace, newlines) are `InvalidChar(i)`; when `cfg.pad` is set an `=` is judged by the padding rule, not by this one;
  - the unused low bits of the last data character must be zero, else `NonCanonical` (RFC 4648 §3.5, decoders MAY reject; this one does);
  - checks run in the order length, characters (left to right), padding, canonical bits, capacity (`OutOfSpace` when `dst` cannot hold the decoded bytes).
  Empty `src` gives `Ok(0)`.

### Percent-encoding

```
pub fn percent_encoded_len(src: []u8, set: PercentSet) -> Option(usize)
pub fn percent_encode(src: []u8, dst: ^[]u8, set: PercentSet) -> Result(usize, EncodingErr)
pub fn percent_decode(src: str, dst: ^[]u8, plus_as_space: bool) -> Result(usize, EncodingErr)
pub fn percent_encode_str(a: lifetime, src: []u8, dst: slice_mut(a, u8), set: PercentSet) -> Result(str(a), EncodingErr)   // (new, L-encoding-4)
```

- `percent_encode_str` is `percent_encode` into `dst` returning a `str(a)` over the written prefix (see `hex_encode_str`).
- `percent_encoded_len` is the exact output size (1 per literal byte, 3 per escaped byte), `None` on overflow of `usize`.
- `percent_encode` writes each byte that the `set` keeps literal as itself, and each other byte as `%` plus two **upper-case** hex digits (so bytes of `0x80` and above, controls, `%` itself and the space are always escaped; a space is `+` under `Form`). The input is arbitrary bytes (typically UTF-8): no normalisation, no validation. `Err(OutOfSpace)` when `dst` is shorter than `percent_encoded_len`.
- `percent_decode` replaces each `%XY` (digits of either case) by the byte `0xXY` and, when `plus_as_space`, each `+` by a space (`0x20`); every other byte is copied unchanged, including bytes that an encoder would have escaped (decoding is lenient about the rest of the text, strict about escapes). `Err(InvalidEscape(i))` for a `%` at `i` not followed by two hex digits. `Err(OutOfSpace)` when `dst` is shorter than the decoded size (at most `src.len`). The decoded bytes may be invalid UTF-8; decoding does not check.

### Fixed-width integers

```
pub fn u16_to_le(v: u16) -> [2]u8
pub fn u16_to_be(v: u16) -> [2]u8
pub fn u16_from_le(b: [2]u8) -> u16
pub fn u16_from_be(b: [2]u8) -> u16
pub fn u32_to_le(v: u32) -> [4]u8
pub fn u32_to_be(v: u32) -> [4]u8
pub fn u32_from_le(b: [4]u8) -> u32
pub fn u32_from_be(b: [4]u8) -> u32
pub fn u64_to_le(v: u64) -> [8]u8
pub fn u64_to_be(v: u64) -> [8]u8
pub fn u64_from_le(b: [8]u8) -> u64
pub fn u64_from_be(b: [8]u8) -> u64

pub fn get_u16_le(src: []u8, off: usize) -> Option(u16)
pub fn get_u16_be(src: []u8, off: usize) -> Option(u16)
pub fn get_u32_le(src: []u8, off: usize) -> Option(u32)
pub fn get_u32_be(src: []u8, off: usize) -> Option(u32)
pub fn get_u64_le(src: []u8, off: usize) -> Option(u64)
pub fn get_u64_be(src: []u8, off: usize) -> Option(u64)

pub fn put_u16_le(dst: ^[]u8, off: usize, v: u16) -> Result(void, EncodingErr)
pub fn put_u16_be(dst: ^[]u8, off: usize, v: u16) -> Result(void, EncodingErr)
pub fn put_u32_le(dst: ^[]u8, off: usize, v: u32) -> Result(void, EncodingErr)
pub fn put_u32_be(dst: ^[]u8, off: usize, v: u32) -> Result(void, EncodingErr)
pub fn put_u64_le(dst: ^[]u8, off: usize, v: u64) -> Result(void, EncodingErr)
pub fn put_u64_be(dst: ^[]u8, off: usize, v: u64) -> Result(void, EncodingErr)

pub fn bswap16(v: u16) -> u16
pub fn bswap32(v: u32) -> u32
pub fn bswap64(v: u64) -> u64
```

- `*_to_le` / `*_to_be` give the bytes of `v`, least significant first (`le`) or most significant first (`be`); `*_from_*` is the inverse; the pair is the identity on every value (`u32_from_le(u32_to_le(v)) == v`) on every target, whatever its endianness.
- `get_*` reads at byte offset `off`: `None` when `off + width > src.len` (computed without overflow, so a huge `off` is `None`, not a wrap); the slice need not be aligned. `put_*` writes at `off`: `Err(OutOfSpace)` in the same condition, and then `dst` is unmodified.
- `bswapN` reverses the byte order of the integer value; it is the prelude method `swap_bytes` (`language.md` §13.1, Q179) under a fixed-width name (`bswap32(x)` is `x.swap_bytes()`), kept for the `get_*`/`put_*` family. Together with `std/target.ENDIAN` it gives host-to-network conversions; the `to_*`/`from_*` pairs are usually preferable because they do not depend on the host order.
- **Signed integers and floats** use the unsigned forms through `as` (a two's-complement reinterpretation, `spec/language.md` §4.8: `put_u32_le(dst, 0, (x as u32))`, `(get_u32_le(src, 0) or 0) as i32`) and `std/math`'s `to_bits`/`from_bits`.
- All O(1), allocation-free; none traps.

## Errors

`EncodingErr` (above), a value in `Result(T, EncodingErr)` (`T` is `usize` for the byte forms and `str(a)` for the `*_str` encoders; the `*_str` encoders fail with the same `OutOfSpace` as their byte forms, and leave `dst` unmodified), convertible into an application error with `ErrFrom(E, EncodingErr)` for `?` (`spec/errors.md` §2.2). `get_*` returns `Option` because the only failure is absence. Compile-time diagnostics raised by misuse: E300 (wrong buffer type, for example a `[]u8` where `str` is expected), E001 (`src` and `dst` borrowed from one array), E505 (`?` without an `ErrFrom` satisfaction).

## Safety

All public functions are safe; the module has no `unsafe` code, no `unsafe satisfy`, and no pointer arithmetic: all indexing uses checked slice access whose bounds have been established by the validation pass, and arithmetic on lengths is done with explicit overflow tests (SafeC integer arithmetic wraps, so each length formula is guarded). Invariants the safe API relies on: the validation pass and the write pass agree on the output length; the destination is only written after both succeed.

## C lowering and platform

Pure C99 over `uint8_t` with shifts and masks; integer byte forms are assembled byte by byte, so they never rely on `memcpy` of an integer, on `htonl`-style functions, on alignment, or on the host's endianness. Lookup tables are `static const uint8_t[256]` arrays in the translation unit that uses them. No library functions are called, so every function is available on freestanding targets and has no `errno`. Generic helpers: none (the module has no generic functions, so there are no instantiations).

## Examples

```
use enc  = include(std/encoding.sc);
use hash = include(std/hash.sc);

fn main() -> i32 {
    const msg: [3]u8 = [97, 98, 99];
    const digest = hash.sha256(msg[..]);                 // [32]u8

    var text: [64]u8;                                    // 2 * 32 hex digits
    const n = enc.hex_encode(digest[..], ^text[..], false) or else (e) { return 1; };
    // text[..n] = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"

    var b64: [4]u8;
    const m = enc.base64_encode(msg[..], ^b64[..], enc.BASE64_STD) or 0;   // "YWJj", m == 4

    var raw: [3]u8;
    const k = enc.base64_decode("YWJj", ^raw[..], enc.BASE64_STD) or 0;    // 3 bytes: a b c

    var pkt: [8]u8;
    enc.put_u32_be(^pkt[..], 0, 0xCAFEBABE) or else (e) { return 2; };     // CA FE BA BE
    const tag = enc.get_u16_le(pkt[..], 2) or 0;                           // 0xBEBA

    return (n + m + k) as i32 + (tag as i32 & 1);
}
```

## Open questions

- **L-encoding-1.** **Resolved (group C):** prefixed function names (`hex_encode`, `base64_encode`). Naming. SafeC has no overloading and no sub-modules, so the encoding is a prefix (`hex_encode`, `base64_encode`, `percent_encode`). Alternative: empty marker structs as namespaces (`Hex.encode`), which needs a decision on empty structs (compare L-rand-7). Recommendation: prefixed functions.
- **L-encoding-2.** **Resolved (group C):** allocating helpers live in `std/str` and `std/vec` (Tier 2), built on the `*_len` functions. Allocating conveniences. A `String` or `Vec(u8)` result needs `std/str`/`std/vec` (Tier 2); this module offers only the `*_len` functions. Recommendation: Tier 2 helpers such as `String.from_hex_bytes(b: []u8) -> String` and `Vec(u8).from_base64(s: str) -> Result(Vec(u8), EncodingErr)` in `std/str` and `std/vec`, implemented with `*_len`, `alloc` and the functions here.
- **L-encoding-3.** **Resolved (group C):** the Base64 decoder is strict only in v1; callers strip whitespace first. Strictness. The Base64 decoder rejects whitespace, non-canonical trailing bits and padding that disagrees with `cfg`; real-world input (MIME, PEM, some URL-safe producers) often has line breaks or optional padding. Options: provide a lenient decoder variant (`base64_decode_lenient`, skipping ASCII whitespace and accepting either padding); or keep strict. Recommendation: strict only in v1; a wrapper can strip whitespace before calling.
- **L-encoding-4.** **Resolved (group C):** `hex_encode_str`, `base64_encode_str` and `percent_encode_str` are added: they encode into `dst: slice_mut(a, u8)` and return a `str(a)` over the written prefix, like `fmt.format_to_str`. The byte forms stay; from `[]u8` input to `str` input use `str.from_bytes` (no check) or `utf8.validate` (checks UTF-8).
- **L-encoding-5.** **Resolved (Q161):** both assumptions are confirmed: `r or else (e) { ... }` on a `Result(void, E)` is legal as a statement (a `void` handler block needs no tail, `spec/language.md` §8.2), and a `pub const` may be a struct literal of constant fields (`spec/language.md` §6.4; lowered to a C static with a designated initializer). The original assumptions were: that `Result(void, E)` with `or else (e) { return 2; }` is usable as a statement on `void` (`spec/errors.md` §2.3 shows `or else` for `T`-valued expressions only; `put_*` returns `Result(void, E)`), and that a constant `Base64Cfg` struct literal is allowed in a `pub const` initialiser (`spec/language.md` §6.4 allows constant expressions and aggregates of floats; confirm struct literals of `bool` fields).
- **L-encoding-6.** **Deferred (group C):** varint, byte cursors, Base32 and streaming encoders; revisit when `Reader`/`Writer` users need them. Deferred: variable-length integers (LEB128/varint), 128-bit integers, a byte cursor (`ByteReader`/`ByteWriter`) over a slice, Base32, and streaming encoders. Recommendation: add the cursor and varint when `std/io` fixes `Reader`/`Writer`.
