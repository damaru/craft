// xfail: prototype case expected a second pragma to fail; several file pragmas are legal (Q203)
// expect: E114 line 3
const A: u32 = 1;
pragma(dynamic);
