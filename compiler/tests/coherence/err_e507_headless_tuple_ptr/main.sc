// expect: E507 line 8
// expect: E507 line 9
// q: Q138
// A tuple and ptr(T) have no head after peeling, so only the requirement's
// unit is legal.
include("lib.sc");

satisfy Show((i32, i32)) { }
satisfy Show(ptr(i32)) { }
