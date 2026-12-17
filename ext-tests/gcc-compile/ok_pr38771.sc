// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38771.c
// tags: portable c89 gcc-ext
// c-note: GNU omitted-middle-operand ternary x ?: x is spelled as an
// c-note: if expression with x in both arms. The unsigned negation is
// c-note: spelled as 0 minus the converted value.
fn foo(x: c_longlong) -> c_ulonglong {
    var v: c_ulonglong = if (x != 0) { x as c_ulonglong } else { x as c_ulonglong };
    var r: c_ulonglong = (0 as c_ulonglong) - v;
    return r;
}
