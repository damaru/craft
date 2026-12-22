// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930208-1.c
// tags: portable c89 needs-libc
// c-note: the anonymous struct inside the union is named Uc; ++ on the
// c-note: c_char byte fields is sequenced as + 1 in c_char; union field
// c-note: accesses are inside unsafe. The -fpermissive harness flag is
// c-note: dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Uc { b3: c_char, b2: c_char, b1: c_char, b0: c_char }
union T { l: c_long, c: Uc }
fn f(u_in: T) -> i32 {
    var u: T = u_in;
    var r: i32 = 0;
    unsafe {
        u.c.b0 = u.c.b0 + (1 as c_char);
        u.c.b3 = u.c.b3 + (1 as c_char);
        r = ((u.c.b1 != (2 as c_char)) || (u.c.b2 != (2 as c_char))) as i32;
    }
    return r;
}
fn main() -> i32 {
    var u: T = T { l: 0 as c_long };
    unsafe {
        u.c.b1 = 2 as c_char;
        u.c.b2 = 2 as c_char;
        u.c.b0 = (0 - 1) as c_char;
        u.c.b3 = (0 - 1) as c_char;
        if (f(u) != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
