// std/str.sc -- the shared conformance stub for std/str.
//
// Only the C-string part the quote tests need; the real unit arrives with M3e.
// Test units reach this file through `-I tests/lib` (see the quote area's
// `// flags:` lines); M3e E08 reuses it instead of writing its own.

pub struct CStr {
    p: ptr const c_char,
}

// text.cstr(s): a C-string view of a compile-time str (spec/lib/str.md, Q161).
// Importing a `fn @` is not implemented yet (M2e e35), so a cross-unit call
// is expected to report E601 for now.
pub fn @cstr(s: token) -> token {
    return quote { CStr { p: $s as ptr const c_char } };
}

pub fn CStr.as_ptr(self: CStr) -> ptr const c_char {
    return self.p;
}
