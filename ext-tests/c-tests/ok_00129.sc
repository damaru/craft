// source: refs/c-testsuite/tests/single-exec/00129.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the typedef struct s s and the #define s s / #undef s pair are
// no-ops in SafeC; the three anonymous structs are named at item level;
// the uninitialised local struct s s is zero-filled because SafeC vars
// need a value; the goto jumps over that declaration as in C; the inner
// int s shadows the outer struct s s in C, but SafeC forbids shadowing
// (E201), so the inner one is named s_in
struct S2_00129 { s: i32 }
struct S1_00129 { s: i32, s1: S2_00129 }
struct S_00129 { s: S1_00129 }
var s2: S_00129 = S_00129 { s: S1_00129 { s: 0, s1: S2_00129 { s: 0 } } };
fn main() -> i32 { unsafe {
    goto s;
    var s: S_00129 = S_00129 { s: S1_00129 { s: 0, s1: S2_00129 { s: 0 } } };
    {
        var s_in: i32 = 0;
        return s_in;
    }
    return s.s.s + s.s.s1.s;
s:
    {
        return 0;
    }
    return 1;
} }
