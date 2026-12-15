// std/str.sc -- the shared conformance stub for std/str.
//
// Only the C-string part the quote tests need; the real unit arrives with M3e.
// Test units reach this file through `-I tests/lib` (see the quote area's
// `// flags:` lines); M3e E08 reuses it instead of writing its own.
//
// The real std/str declares `pub comptime fn cstr(s: str) -> CStr(static)` as a
// compiler-provided intrinsic that emits a NUL-terminated static array (Q161),
// and `CStr(a).as_ptr(self: CStr(a)) -> ptr const c_char` to lend that
// pointer.  Neither is writable in SafeC today, which is why this stub keeps
// the compile-time `str` itself in a private field and the quote test hands
// the whole value to its foreign printer:
//
// * `as_ptr` needs a value of type `ptr const c_char`, and nothing here can
//   produce one from a `str`: the explicit cast `s as ptr const c_char` is
//   E314 (`cast_class` has no `str` row, src/sema/traits.c), and `str` in
//   result position does not coerce either (E300).  The one `str` -> C
//   `char *` step the compiler performs is an argument of a *foreign*
//   declaration only (src/sema/call.c, n24), where the emitter wraps it in
//   `sc_cstr`; that needs a `str` argument, not a pointer read out of a
//   `CStr` field.
// * the Q161 intrinsic is M3e: it must emit its own NUL-terminated static
//   array and reject an interior NUL (E601) at compile time.
//
// A `ptr const c_char` field of an exported struct does survive the unit
// interface today (checked 2026-12-12), so the field's *type* is not the
// obstacle; producing the pointer is.

pub struct CStr {
    s: str(static),
}

// text.cstr(s): the CStr of a compile-time str.
pub comptime fn cstr(s: token) -> token {
    return quote { CStr { s: $s } };
}
