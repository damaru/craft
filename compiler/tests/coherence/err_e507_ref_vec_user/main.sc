// expect: E507 line 7
// q: Q138
// Peeling `ref` reaches the head type `Vec`, declared in lib.sc; this user
// unit is neither the requirement's unit nor the head's, so it is E507.
include("lib.sc");

satisfy Show(ref(Vec(i32))) { }
