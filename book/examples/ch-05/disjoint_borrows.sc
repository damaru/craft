struct Pair {
    a: i32,
    b: i32,
}

fn add_to(dst: ^i32, src: &i32) -> void {
    *dst += *src;
}

fn main() -> i32 {
    var p = Pair { a: 10, b: 32 };
    const ra = &p.a;
    const mb = ^p.b;
    add_to(mb, ra);
    swap(^p.a, ^p.b);
    return p.a;
}