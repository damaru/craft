// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34648.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: the dg option lines are dropped; the const attribute on bar is
// c-note: dropped. Every (*bar())[a[*x]] table probe and (*x) step is
// c-note: sequenced through temps inside unsafe, with the char index
// c-note: converted via c_ushort to usize and the 0x2000 mask in c_ushort.
// c-note: Post/pre-increments of *x are spelled as temp reads and writes.
extern "C" {
    fn bar() -> ptr ptr const c_ushort;
}
var a: ptr const c_char = null;
var b: i32 = 0;
var c: c_char = 0;
fn foo(x: ptr i32) -> c_char {
    var r: c_char = 0;
    var bv: i32 = 0;
    unsafe {
        c = 0 as c_char;
        bv = b;
    }
    if (bv == 0) {
        unsafe {
            while (true) {
                var xv: i32 = *x;
                var av: c_char = a[xv as usize];
                var hv: c_ushort = (*bar())[(av as c_ushort) as usize];
                if ((hv & (0x2000 as c_ushort)) == (0 as c_ushort)) { break; }
                *x = xv + 1;
            }
        }
        var isdash: bool = false;
        unsafe {
            var xv1: i32 = *x;
            xv1 += 1;
            *x = xv1;
            isdash = (a[xv1 as usize] == '-' as c_char);
        }
        if (isdash) {
            var cond2: bool = false;
            unsafe {
                var xv2: i32 = *x;
                *x = xv2 + 1;
                var xv3: i32 = *x;
                var av3: c_char = a[xv3 as usize];
                var hv3: c_ushort = (*bar())[(av3 as c_ushort) as usize];
                cond2 = (av3 != (0 as c_char)) && ((hv3 & (0x2000 as c_ushort)) == (0 as c_ushort));
            }
            if (cond2) { return '?' as c_char; }
        }
        var cond3: bool = false;
        unsafe {
            var xv4: i32 = *x;
            var av4: c_char = a[xv4 as usize];
            var hv4: c_ushort = (*bar())[(av4 as c_ushort) as usize];
            cond3 = (av4 == (0 as c_char)) || ((hv4 & (0x2000 as c_ushort)) != (0 as c_ushort));
        }
        if (cond3) {
            unsafe {
                while (true) {
                    var xv5: i32 = *x;
                    var av5: c_char = a[xv5 as usize];
                    var hv5: c_ushort = (*bar())[(av5 as c_ushort) as usize];
                    if ((hv5 & (0x2000 as c_ushort)) == (0 as c_ushort)) { break; }
                    *x = xv5 + 1;
                }
            }
            return 0 as c_char;
        }
    }
    unsafe {
        var xv6: i32 = *x;
        r = a[xv6 as usize];
        var av6: c_char = a[xv6 as usize];
        var hv6: c_ushort = (*bar())[(av6 as c_ushort) as usize];
        b = if ((av6 != (0 as c_char)) && ((hv6 & (0x2000 as c_ushort)) == (0 as c_ushort))) { 1 } else { 0 };
    }
    return r;
}
