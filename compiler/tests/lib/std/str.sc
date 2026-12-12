// std/str.sc -- the shared conformance stub for std/str.
//
// Only the C-string part the quote tests need; the real unit arrives with M3e.
// Test units reach this file through `-I tests/lib` (see the quote area's
// `// flags:` lines); M3e E08 reuses it instead of writing its own.
//
// The real std/str declares `pub fn @cstr(s: str) -> CStr(static)` as a
// compiler-provided intrinsic that emits a NUL-terminated static array (Q161).
// Neither that intrinsic nor the `str` -> `ptr const c_char` conversion exists
// yet (the conversion is E314), and a `ptr`-typed field does not survive the
// interface yet (a cross-unit literal of it reports E300), so the stub keeps
// the compile-time `str` itself in a private field; the quote test then passes
// the whole value to its foreign printer.

pub struct CStr {
    s: str(static),
}

// text.cstr(s): the CStr of a compile-time str.
pub fn @cstr(s: token) -> token {
    return quote { CStr { s: $s } };
}
