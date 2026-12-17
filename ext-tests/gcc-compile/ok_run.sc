// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/run.c
// tags: portable c89
// c-note: the inner for loop with --ii in its condition is spelled
// c-note: as a while loop that decrements then breaks at zero;
// c-note: 65535 converted to short is -1, built as 0 - 1; the
// c-note: function-local typedef is moved to file scope (E399).
type xtype = c_short;
fn main() -> i32 {
    var i: xtype = 0;
    while (i < 100) {
        var ii: xtype = 0;
        ii = ii - (1 as c_short);
        while (true) {
            ii = ii - (1 as c_short);
            if (ii == (0 as c_short)) {
                break;
            }
        }
        i = i + (1 as c_short);
    }
    return 0;
}
