// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83069.c
// tags: portable c89 needs-cpp
// c-note: #define MAX 98 becomes a const; the parameter named in (a SafeC
// c-note: keyword) is renamed inp. *res += a * inp is spelled out in unsafe.
const MAX: c_ulong = 98;
fn foo(res: ptr c_ulong, inp: c_ulong) -> void {
    for (var a: c_ulong = 0 as c_ulong; a < MAX; a += (1 as c_ulong)) {
        for (var b: c_ulong = 0 as c_ulong; b < MAX; b += (1 as c_ulong)) {
            for (var c1: c_ulong = 0 as c_ulong; c1 < MAX; c1 += (1 as c_ulong)) {
                for (var d: c_ulong = 0 as c_ulong; d < MAX; d += (1 as c_ulong)) {
                    for (var e1: c_ulong = 0 as c_ulong; e1 < MAX; e1 += (1 as c_ulong)) {
                        for (var f1: c_ulong = 0 as c_ulong; f1 < MAX; f1 += (1 as c_ulong)) {
                            for (var g1: c_ulong = 0 as c_ulong; g1 < MAX; g1 += (1 as c_ulong)) {
                                unsafe {
                                    *res = *res + (a * inp);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
