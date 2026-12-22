// expect: E603 line 6
// Q179/Q119: a float constant in array-length position is E603 at the
// length.  (A float named by a `const` is already E603 at its own
// declaration, so the length has to be the literal for this position to be
// the one reported.)
const A: [1.5]u8 = [];
