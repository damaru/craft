// q: Q166
// A method whose result is `str` returns it by value, and the builtin
// `str.from_bytes` associated function does the same over a byte array.
struct Circle { r: f32 }

fn Circle.label(self: &Circle) -> str {
    return "circle";
}

fn bytes(a: [4]u8) -> str {
    return str.from_bytes(a);
}

fn f() -> str {
    const c: Circle = Circle{ r: 1.0 };
    return c.label();
}
