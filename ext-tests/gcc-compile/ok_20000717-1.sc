// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000717-1.c
// tags: portable c89
// c-note: (*a++) * (*b++) is sequenced (read, then step each var
// c-note: parameter); the product is formed in i32 and narrowed back to
// c-note: c_short for sum.
fn inner_product(var a: ptr c_short, var b: ptr c_short) -> c_short {
    var sum: c_short = 0;
    for (var i: i32 = 9; i >= 0; i -= 1) {
        var prod: i32 = 0;
        unsafe {
            prod = ((*a) as i32) * ((*b) as i32);
            a = a + 1;
            b = b + 1;
        }
        sum = ((sum as i32) + prod) as c_short;
    }
    return sum;
}
