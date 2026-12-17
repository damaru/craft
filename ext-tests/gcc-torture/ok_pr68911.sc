// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68911.c
// tags: portable c89 needs-libc
// c-note: goto die is rewritten with a died flag and breaks;
// c-note: ++timeout is sequenced as increment then compare;
// c-note: a = e = ~(b && d) is sequenced through temporaries.
extern "C" {
    fn abort() -> void;
}
var a: c_char = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: c_short = 0;
fn main() -> i32 {
    unsafe {
        var e: c_uint = 2;
        var timeout: c_uint = 0;
        var died: i32 = 0;
        while (c < 2) {
            var f: i32 = (((~e) / (7 as c_uint)) as i32);
            if (f != 0) {
                var bv: i32 = if (b != 0 || (d as i32) != 0) { 1 } else { 0 };
                var nv: c_uint = (~(bv as c_uint));
                e = nv;
                a = nv as c_char;
            }
            while (e < (94 as c_uint)) {
                e += 1;
                timeout += 1;
                if (timeout > (100 as c_uint)) {
                    died = 1;
                    break;
                }
            }
            if (died != 0) {
                break;
            }
            c += 1;
        }
        if (died != 0) {
            abort();
        }
        return 0;
    }
}
