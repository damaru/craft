// The body's block is the definition site, and it is all a body name may see:
// a caller's local is not in scope inside a `fn @` body, so a literal name the
// body did not declare stays unresolved.  Opening the caller scope to the body
// would make `secret` resolve here; the fix must not do that (Q152).
// expect: E200 line 11 col 34
// expect: E200 line 11 col 34
// expect: E200 line 11 col 34
use m = include("../../std/meta.sc");

fn @peek() -> bool {
    return m.type_name(m.type_of(secret)) == "i32";
}

fn main() -> i32 {
    const secret: i32 = 1;
    m.static_assert(peek(), "a caller name is not visible");
    return 0;
}
