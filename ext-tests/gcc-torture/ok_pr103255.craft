// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr103255.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: ADDR resolves to 0x400000 (__SIZEOF_POINTER__ >= 4 on
// c-note: LP64); __builtin_offsetof(struct H, b) is the concrete
// c-note: offset 4. The integer-to-pointer cast is inside unsafe;
// c-note: volatile on t is dropped. struct H becomes H_s.
struct H_s {
    a: c_uint,
    b: c_uint,
    c: c_uint
}
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var h: ptr H_s = null;
    var t: i32 = 1;
    var o: c_ulong = 32 as c_ulong;
    while (o <= (32 as c_ulong)) {
        var u: ptr H_s = null;
        unsafe {
            const addr_u: u64 = 0x400000;
            u = ((addr_u as c_ulong) + o) as ptr H_s;
        }
        if (t != 0) {
            h = u;
            break;
        }
        o = o + 4096;
    }
    if (h == null) {
        return 0;
    }
    var tt: ptr c_uint = null;
    var ttv: usize = 0 as usize;
    unsafe {
        tt = (&(*h).b) as ptr c_uint;
        ttv = tt as usize;
    }
    const base_u: u64 = 0x400000;
    var expect: usize = ((base_u + (32 as u64)) + (4 as u64)) as usize;
    if (ttv != expect) {
        abort();
    }
    return 0;
}
