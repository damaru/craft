// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82389.c
// tags: portable c89
extern "C" {
    fn bar(a: c_short) -> void;
}
fn foo() -> void {
    var a: [5]c_short = [0, ..];
    for (var b: i32 = -1290603998; b < 5; b += 1) {
        a[b as usize] = 0 as c_short;
    }
    bar(a[3 as usize]);
}
