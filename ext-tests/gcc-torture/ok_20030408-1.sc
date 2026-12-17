// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030408-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcpy becomes cinclude memcpy with ptr void casts in
// c-note: unsafe; struct designated initializers become field literals
// c-note: (omitted fields zero-fill); chained byte checks are split into
// c-note: separate if statements because || is non-associative.
use string = cinclude("string.h");
struct foo {
    a: c_char, b: c_char, c: c_char, d: c_char, e: c_char,
    f: c_char, g: c_char, h: c_char, i: c_char, j: c_char,
}
extern "C" {
    fn abort() diverges;
}
fn test1() -> i32 {
    const X: [8]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 'G' as c_char, 'H' as c_char];
    var buffer: [8]c_char = [0, ..];
    unsafe {
        string.memcpy((&buffer[0]) as ptr void, (&X[0]) as ptr const void, 8);
    }
    if (buffer[0] != ('A' as c_char)) { abort(); }
    if (buffer[1] != ('B' as c_char)) { abort(); }
    if (buffer[2] != ('C' as c_char)) { abort(); }
    if (buffer[3] != ('D' as c_char)) { abort(); }
    if (buffer[4] != ('E' as c_char)) { abort(); }
    if (buffer[5] != ('F' as c_char)) { abort(); }
    if (buffer[6] != ('G' as c_char)) { abort(); }
    if (buffer[7] != ('H' as c_char)) { abort(); }
    return 0;
}
fn test2() -> i32 {
    const X: [10]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, ..];
    var buffer: [10]c_char = [0, ..];
    unsafe {
        string.memcpy((&buffer[0]) as ptr void, (&X[0]) as ptr const void, 10);
    }
    if (buffer[0] != ('A' as c_char)) { abort(); }
    if (buffer[1] != ('B' as c_char)) { abort(); }
    if (buffer[2] != ('C' as c_char)) { abort(); }
    if (buffer[3] != ('D' as c_char)) { abort(); }
    if (buffer[4] != ('E' as c_char)) { abort(); }
    if (buffer[5] != (0 as c_char)) { abort(); }
    if (buffer[6] != (0 as c_char)) { abort(); }
    if (buffer[7] != (0 as c_char)) { abort(); }
    if (buffer[8] != (0 as c_char)) { abort(); }
    if (buffer[9] != (0 as c_char)) { abort(); }
    return 0;
}
fn test3() -> i32 {
    const X: foo = foo { a: 'A' as c_char, c: 'C' as c_char, e: 'E' as c_char, g: 'G' as c_char, i: 'I' as c_char };
    var buffer: [10]c_char = [0, ..];
    unsafe {
        string.memcpy((&buffer[0]) as ptr void, (&X) as ptr const void, 10);
    }
    if (buffer[0] != ('A' as c_char)) { abort(); }
    if (buffer[1] != (0 as c_char)) { abort(); }
    if (buffer[2] != ('C' as c_char)) { abort(); }
    if (buffer[3] != (0 as c_char)) { abort(); }
    if (buffer[4] != ('E' as c_char)) { abort(); }
    if (buffer[5] != (0 as c_char)) { abort(); }
    if (buffer[6] != ('G' as c_char)) { abort(); }
    if (buffer[7] != (0 as c_char)) { abort(); }
    if (buffer[8] != ('I' as c_char)) { abort(); }
    if (buffer[9] != (0 as c_char)) { abort(); }
    return 0;
}
fn test4() -> i32 {
    const X: foo = foo { b: 'B' as c_char, d: 'D' as c_char, f: 'F' as c_char, h: 'H' as c_char, j: 'J' as c_char };
    var buffer: [10]c_char = [0, ..];
    unsafe {
        string.memcpy((&buffer[0]) as ptr void, (&X) as ptr const void, 10);
    }
    if (buffer[0] != (0 as c_char)) { abort(); }
    if (buffer[1] != ('B' as c_char)) { abort(); }
    if (buffer[2] != (0 as c_char)) { abort(); }
    if (buffer[3] != ('D' as c_char)) { abort(); }
    if (buffer[4] != (0 as c_char)) { abort(); }
    if (buffer[5] != ('F' as c_char)) { abort(); }
    if (buffer[6] != (0 as c_char)) { abort(); }
    if (buffer[7] != ('H' as c_char)) { abort(); }
    if (buffer[8] != (0 as c_char)) { abort(); }
    if (buffer[9] != ('J' as c_char)) { abort(); }
    return 0;
}
fn main() -> i32 {
    test1();
    test2();
    test3();
    test4();
    return 0;
}
