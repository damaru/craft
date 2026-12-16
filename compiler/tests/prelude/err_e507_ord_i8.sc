// expect: E507 line 6
// q: Q95
// Ord is a prelude requirement and i8 a primitive: a satisfaction is legal
// only in a prelude unit, so a user `satisfy Ord(i8)` is E507 (H.3 place 1,
// G.4.0).
satisfy Ord(i8) { }
