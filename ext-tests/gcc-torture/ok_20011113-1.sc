// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011113-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __SIZE_TYPE__ maps to usize; bit-fields a/b/c become plain c_uint
// c-note: fields (the test only packs integer values, no layout assertion);
// c-note: the pointer typedef T stays an alias of ptr TData; memcpy comes from
// c-note: cinclude string.h; sizeof u becomes sizeof(U); large constants are
// c-note: built from 16-bit chunks because literals above i32 range are
// c-note: rejected by the checker.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct TData { a: c_uint, b: c_uint, c: c_uint, d: [4]c_long }
type T = ptr TData;
struct U { r: [3]c_long }
var t: TData = TData { a: 26 as c_uint, b: 0 as c_uint, c: 0 as c_uint, d: [0 as c_long, 21 as c_long, 22 as c_long, 23 as c_long] };

fn foo(x: T) -> T {
    var d: U = U { r: [0 as c_long, 0 as c_long, 0 as c_long] };
    var u: U = U { r: [0 as c_long, 0 as c_long, 0 as c_long] };
    unsafe {
        cs.memcpy((&u) as ptr void, (&(*x).d[1]) as ptr const void, sizeof(U));
        d = u;
        return bar(d, (*x).b);
    }
}

fn baz(x: T) -> T {
    var d: U = U { r: [0 as c_long, 0 as c_long, 0 as c_long] };
    var u: U = U { r: [0 as c_long, 0 as c_long, 0 as c_long] };
    unsafe {
        d.r[0] = (0x12345 as c_long) * (0x10000 as c_long) + (0x6789 as c_long);
        d.r[1] = (0xfedcb as c_long) * (0x10000 as c_long) + (0xa987 as c_long);
        d.r[2] = (0xabcde as c_long) * (0x10000 as c_long) + (0xf123 as c_long);
        cs.memcpy((&u) as ptr void, (&(*x).d[1]) as ptr const void, sizeof(U));
        d = u;
        return bar(d, (*x).b);
    }
}

fn bar(d: U, m: c_uint) -> T {
    if d.r[0] != (21 as c_long) || d.r[1] != (22 as c_long) || d.r[2] != (23 as c_long) {
        abort();
    }
    return null;
}

fn main() -> i32 {
    unsafe {
        baz((&t) as ptr TData);
        foo((&t) as ptr TData);
    }
    exit(0);
    return 0;
}
