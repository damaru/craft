// source: refs/rust/src/llvm-project/clang/test/Sema/integral-to-ptr.c
// tags: sema c11
// review: ok
// c-note: upstream (one line, -std=c11) is `int x(void){ e: b: ;
 // return &&e - &&b < x; }` with expected-warning "ordered comparison
// between pointer and integer": GNU label-address (&&e/&&b) values are
// subtracted and ordered-compared against the function x. SafeC has no
// label addresses, no ptr arithmetic/comparison that lowers (most
// derefs and ptr comparisons do not lower; null to a ptr param does not
// lower), so the labels become two i32 locals (offsets 0 and 1) and the
// expression becomes the same shape on integers: (e_off - b_off) < x_val,
// returned as i32 0/1 via an explicit comparison in a local (bool locals
// do not lower). The function keeps the name x; its label-address body
// is modelled as above. main added (C test has none) -- note C x is
// the function itself; here main returns x()'s boolean result so main
// can call it without recursion.
fn x() -> i32 {
    var e_off: i32 = 0;
    var b_off: i32 = 1;
    var diff: i32 = e_off - b_off;
    var r: i32 = 0;
    if (diff < 0) {
        r = 1;
    }
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (x() != 1) { bad += 1; }
    return bad;
}
