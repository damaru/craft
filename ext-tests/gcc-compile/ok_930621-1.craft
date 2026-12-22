// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930621-1.c
// tags: portable c89 needs-cpp
// c-note: BYTEMEM_SIZE resolves to 45000L (STACK_SIZE is undefined);
// c-note: the arrays are var globals read inside unsafe with indices
// c-note: converted as usize; the missing return gains a return 0.
var bytestart: [5001]i32 = [0, ..];
var modtext: [401]c_uchar = [0, ..];
var bytemem: [2][45001]c_uchar = [[0, ..], ..];
fn modlookup(l: i32) -> c_long {
    var c: c_schar = 0;
    var j: c_long = 0;
    var k: c_long = 0;
    var w: c_schar = 0;
    var p: c_long = 0;
    while (p != 0) {
        var cond: bool = false;
        unsafe {
            cond = (k < (bytestart[(p + 2) as usize] as c_long)) && (j <= (l as c_long)) && (modtext[j as usize] == bytemem[w as usize][k as usize]);
        }
        while (cond) {
            k += 1;
            j += 1;
            unsafe {
                cond = (k < (bytestart[(p + 2) as usize] as c_long)) && (j <= (l as c_long)) && (modtext[j as usize] == bytemem[w as usize][k as usize]);
            }
        }
        var keq: bool = false;
        var jgt: bool = false;
        var lt: bool = false;
        unsafe {
            keq = k == (bytestart[(p + 2) as usize] as c_long);
            jgt = j > (l as c_long);
            lt = modtext[j as usize] < bytemem[w as usize][k as usize];
        }
        if (keq) {
            if (jgt) {
                c = 1 as c_schar;
            } else {
                c = 4 as c_schar;
            }
        } else if (jgt) {
            c = 3 as c_schar;
        } else if (lt) {
            c = 0 as c_schar;
        } else {
            c = 2 as c_schar;
        }
    }
    return 0;
}
