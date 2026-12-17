// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010924-1.c
// tags: portable c89 needs-libc
// c-note: anonymous structs become A1..A4; the char* pointing to "62" and
// c-note: the flexible arrays initialized from strings or lists become fixed
// c-note: char arrays sized by their initializers.
extern "C" {
    fn abort() -> void;
}
struct A1 { a1c: c_char, a1p: [3]c_char }
struct A2 { a2c: c_char, a2p: [2]c_char }
struct A3 { a3c: c_char, a3p: [2]c_char }
struct A4 { a4c: c_char, a4p: [2]c_char }

const a1: A1 = A1 { a1c: '4' as c_char, a1p: ['6' as c_char, '2' as c_char, 0 as c_char] };
const a2: A2 = A2 { a2c: 'v' as c_char, a2p: ['c' as c_char, 'q' as c_char] };
const a3: A3 = A3 { a3c: 'o' as c_char, a3p: ['w' as c_char, 'x' as c_char] };
const a4: A4 = A4 { a4c: '9' as c_char, a4p: ['e' as c_char, 'b' as c_char] };

fn main() -> i32 {
    if a1.a1c != ('4' as c_char) { abort(); }
    if a1.a1p[0] != ('6' as c_char) { abort(); }
    if a1.a1p[1] != ('2' as c_char) { abort(); }
    if a1.a1p[2] != (0 as c_char) { abort(); }
    if a2.a2c != ('v' as c_char) { abort(); }
    if a2.a2p[0] != ('c' as c_char) { abort(); }
    if a2.a2p[1] != ('q' as c_char) { abort(); }
    if a3.a3c != ('o' as c_char) { abort(); }
    if a3.a3p[0] != ('w' as c_char) { abort(); }
    if a3.a3p[1] != ('x' as c_char) { abort(); }
    if a4.a4c != ('9' as c_char) { abort(); }
    if a4.a4p[0] != ('e' as c_char) { abort(); }
    if a4.a4p[1] != ('b' as c_char) { abort(); }
    return 0;
}
