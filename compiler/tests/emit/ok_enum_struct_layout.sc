// q: Q50
// Plain enum without `: T` matches C `enum` (int width/align) directly, as a
// struct field, and inside a generic Option payload.
enum E { A, B }
struct S { e: E, us: c_ushort }

fn main() -> i32 {
    var s: S = S { e: E.A, us: 0 };
    const o: Option(E) = Option.Some(E.B);
    if sizeof(E) != 4 { return 1; }
    if sizeof(S) != 8 { return 2; }
    if sizeof(Option(E)) != 8 { return 3; }
    if s.us != 0 { return 4; }
    return match o { Option.Some(v) => (v as i32) - 1, Option.None => 5 };
}
