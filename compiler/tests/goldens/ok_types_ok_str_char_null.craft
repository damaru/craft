// dump: hir
// q: Q83
// str, char and null: a string literal is str(static), a raw string has the
// same type, a character literal is char, and null is a null ptr(T).
fn f(s: str, c: char) -> bool {
    const t: str = "text";
    const raw: str = r#"raw "x""#;
    const nl: str = "a\nb";
    var p: ptr(i32) = null;
    var q: ptr(u8) = null;
    return c == 'a' && p == null && q == null;
}
