// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53411.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: the fn1/fn2 prototypes become extern "C" declarations;
// c-note: the K&R definition of fn3 is normalised to a typed
// c-note: parameter. C precedence in the h assignment is spelled
// c-note: with temporaries: (fn3(i | ((0 <= c) ^ 9)) != b) | d, & 8.
// c-note: var-global accesses are inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
extern "C" {
    fn fn1() -> void;
    fn fn2() -> i32;
}
fn fn3(x: i32) -> i32 {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    return if (av != 0) { 0 } else { x };
}
fn fn4(x: c_char) -> void {
    var i: i32 = 0;
    var j: i32 = 0;
    var k: i32 = 0;
    unsafe {
        while (e != 0) {
            e += 1;
            if (fn2() != 0) {
                f = 1;
                k = 0;
                while (k <= 1) {
                    j = ~(x as i32);
                    i = f * j;
                    var arg: i32 = i | (((if (0 <= c) { 1 } else { 0 })) ^ 9);
                    var cmp: i32 = if (fn3(arg) != b) { 1 } else { 0 };
                    h = (cmp | d) & 8;
                    g = (x as i32) | 1;
                    fn1();
                    k += 1;
                }
            }
        }
        c = x as i32;
    }
}
