// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr70263-1.c
// tags: portable c89
// c-note: The post- and pre-decrements in index expressions are sequenced
// c-note: explicitly inside unsafe, in C evaluation order. The do-while
// c-note: becomes while(true) with a tail break on n. The discarded a[c--]
// c-note: read is kept as an index expression statement in unsafe.
var a: [91]i32 = [0, ..];
var b: i32 = 0;
var c: i32 = 0;
fn fn1() -> void {
    var n: i32 = 0;
    var m: i32 = 0;
    while (true) {
        unsafe {
            var oldc: i32 = c;
            c = c - 1;
            a[oldc as usize];
            c = c - 1;
            a[c as usize] = m;
            m = m - 1;
            a[m as usize] = b;
        }
        if (n == 0) {
            break;
        }
    }
}
