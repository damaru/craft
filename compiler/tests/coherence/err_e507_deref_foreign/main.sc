// expect: E507 line 6
// q: Q155
// Deref is written only in the unit that declares the type; this unit is not
// that unit.
include("lib.sc");
satisfy Deref(Foreign, i32) { }
