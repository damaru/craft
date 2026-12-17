// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20120427-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: Implicit-int return type and -fpermissive normalized to -> i32.
// c-note: return -(a->sig < b->sig) spelled with an explicit 0/1 local.
// c-note: Global array sa accessed in unsafe via element addresses.
struct sreal { sig: c_uint, exp: i32 }
var sa: [4]sreal = [sreal { sig: 0 as c_uint, exp: 0 }, sreal { sig: 1 as c_uint, exp: 0 }, sreal { sig: 0 as c_uint, exp: 1 }, sreal { sig: 1 as c_uint, exp: 1 }];
extern "C" {
    fn abort() -> void;
}
fn sreal_compare(a: ptr sreal, b: ptr sreal) -> i32 {
    var ap: ptr sreal = a;
    var bp: ptr sreal = b;
    unsafe {
        if ((*ap).exp > (*bp).exp) {
            return 1;
        }
        if ((*ap).exp < (*bp).exp) {
            return 0 - 1;
        }
        if ((*ap).sig > (*bp).sig) {
            return 1;
        }
                var lt: i32 = if ((*ap).sig < (*bp).sig) { 1 } else { 0 };
        return 0 - lt;
    }
}
fn main() -> i32 {
    var i: i32 = 0;
    while (i <= 3) {
        var j: i32 = 0;
        while (j < 3) {
            unsafe {
                if (i < j && sreal_compare((&sa[i as usize]) as ptr sreal, (&sa[j as usize]) as ptr sreal) != 0 - 1) {
                    abort();
                }
                if (i == j && sreal_compare((&sa[i as usize]) as ptr sreal, (&sa[j as usize]) as ptr sreal) != 0) {
                    abort();
                }
                if (i > j && sreal_compare((&sa[i as usize]) as ptr sreal, (&sa[j as usize]) as ptr sreal) != 1) {
                    abort();
                }
            }
            j += 1;
        }
        i += 1;
    }
    return 0;
}
