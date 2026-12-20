# Proposal: Align `CStr.as_str` / `CString.as_str` with SafeC's Byte-Oriented `str(a)`

Status: **Adopted and implemented (2026-12-20)** — `CStr.as_str`/`CString.as_str` return infallible `str(a)` with `as_utf8()` in `compiler/std/str.sc`.
Target phase: **Opportunistic (`std-prototype` / M6–M8 — Tier 6, order #22)** — small stdlib API fix to apply whenever `std/str` is implemented; zero compiler impact.
Amends: `spec/memory.md` §4, §4a; `spec/lib/str.md`.

---

## 1. Problem

`spec/memory.md` §4 makes a deliberate, well-justified systems design choice:
- `str(a)` and `String` are **raw byte sequences (`u8`) with no UTF-8 invariant**, enabling zero-copy C FFI and OS path/argument handling (`String.as_str(&s)` is infallible and returns `str(a)`).
- UTF-8 validation and decoding live explicitly in `std/utf8` (`utf8.validate(s)`).

However, `spec/memory.md` §4a contradicts this model for `CStr(a)` and `CString`:
- `CStr.as_str(self)` and `CString.as_str(self)` return `Result(str(a), Utf8Err)`—enforcing UTF-8 validation in order to return `str(a)`, a type that **does not carry a UTF-8 invariant**!

This creates an API inconsistency:
- Users who want a raw `str(a)` from a C string (e.g., POSIX filenames, `argv`, environment values, or raw C buffers) are forced to either handle a spurious `Utf8Err` or bypass `as_str` via `as_bytes()`.
- Users who *do* want UTF-8 validation get a `str(a)` whose type does not remember that it was validated anyway, unlike `utf8.validate(cs.as_str())`.

---

## 2. Design

Make `CStr(a)` and `CString` 100% consistent with `String` and `str(a)`:

1. **`CStr.as_str(a: lifetime, self: CStr(a)) -> str(a)`** (and **`CString.as_str(a: lifetime, self: ref(a, CString)) -> str(a)`**):
   - **Infallible**, zero-copy: returns the `str(a)` view of the bytes **excluding the trailing NUL** (O(1) if `CStr` caches length, or `strlen` if pointer-only).
   - Matches `String.as_str` (`-> str(a)`, infallible) and `str(a)`'s raw-byte contract.
2. **`CStr.as_bytes_with_nul(a: lifetime, self: CStr(a)) -> []u8`** (and `CString.as_bytes_with_nul`):
   - Infallible, returns the byte slice **including** the trailing `\0`.
3. **Explicit UTF-8 validation via `std/utf8` (or optional helper `as_utf8`):**
   - Users who want UTF-8 validation write `utf8.validate(cs.as_str())?` (or `cs.to_utf8_str() -> str(a) or utf8.Utf8Err` if a convenience method is desired), making the UTF-8 check explicit in the method name rather than hidden inside `as_str`.

---

## 3. Proposed Specification Changes

1. **`spec/memory.md` §4a:**
   - Change `CStr.as_str` and `CString.as_str` signatures from `-> Result(str(a), Utf8Err)` to infallible `-> str(a)` (bytes up to, excluding, the trailing NUL).
   - Add `as_utf8(a: lifetime, ...) -> str(a) or utf8.Utf8Err` (delegating to `utf8.validate(self.as_str())`) for callers that want explicit UTF-8 validation.
2. **`spec/lib/str.md`:** Update `CStr` and `CString` method tables to match.

---

## 4. Examples

```safec
// Consistent with String.as_str (infallible raw-byte str):
const s: str = cstr.as_str();

// Explicit when UTF-8 validation is actually desired:
const valid: str = cstr.as_utf8()?;
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Small API fix while `std/str` is still pre-v1; removes a surprising mismatch between `String.as_str` and `CStr.as_str`.
- **Open Question:** None.
