// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E114 line 3
pragma(dynamic);
pragma(packed);
struct S { a: u8 }
