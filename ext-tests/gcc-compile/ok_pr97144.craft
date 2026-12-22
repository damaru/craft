// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr97144.c
// tags: portable c89 gcc-ext
// c-note: the global pointer h = e cannot be an item-level
// c-note: initialiser (address of a var global); it is formed
// c-note: in j, which is where the C code assigns it before
// c-note: any use. The label k / goto k restart of the outer
// c-note: loop becomes a continue of the rewritten while loop.
var a: i32 = 0;
var b: i32 = 5;
var c: i32 = 3;
var d: c_char = 0 as c_char;
var e: [1]c_char = [0 as c_char];
var f: [3]i32 = [0, 0, 1];
var g: c_short = 0 as c_short;
var h: ptr c_char = null;
fn i() -> void {
    unsafe {
        b = a;
    }
}
fn j() -> void {
    unsafe {
        h = (&e[0]) as ptr c_char;
        if (f[2] != 0) {
            while (true) {
                c = 0;
                while (c <= 4) {
                    g = 0 as c_short;
                    while (g <= (4 as c_short)) {
                        var idx: usize = ((g as i32) + 4) as usize;
                        f[idx] = f[idx] & 2;
                        g = ((g as i32) + 1) as c_short;
                    }
                    c += 1;
                }
                if (d != (0 as c_char)) {
                    continue;
                }
            }
        }
    }
}
fn l() -> void {
    j();
    unsafe {
        c = 0;
    }
}
