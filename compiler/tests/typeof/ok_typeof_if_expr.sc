// q: Q199
fn f() -> usize {
    var x: typeof(if (0 != 0) { 1 } else { 2 }) = 0;
    return sizeof(typeof(if (0 != 0) { x } else { 2 }));
}
