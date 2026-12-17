// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050502-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: *(*x)++ in bar is sequenced explicitly (read the char, then
// c-note: advance *x); x[i++] in foo likewise. The specifier quote
// c-note: tests compare against numeric codes 39 and 34. _Bool
// c-note: parameters become bool (true/false at the calls). String
// c-note: literals become local c_char arrays so their addresses can
// c-note: be taken; noinline attributes are dropped. Dereferences
// c-note: and pointer indexing are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn bar(x: ptr ptr const c_char) -> i32 {
    unsafe {
        var ap: ptr const c_char = *x;
        var ch: c_char = *ap;
        *x = ap + 1;
        return ch as i32;
    }
}
fn baz(c: i32) -> i32 {
    return (c != (64 as i32)) as i32;
}
fn foo(w: ptr ptr const c_char, x: ptr c_char, y: bool, z: bool) -> void {
    var c: i32 = bar(w);
    var i: usize = 0;
    while (true) {
        unsafe {
            x[i] = c as c_char;
        }
        i += 1;
        c = bar(w);
        if (y && c == (39 as i32)) {
            break;
        }
        if (z && c == (34 as i32)) {
            break;
        }
        if (!y && !z && baz(c) == 0) {
            break;
        }
    }
    unsafe {
        x[i] = 0 as c_char;
    }
}
fn main() -> i32 {
    var buf: [64]c_char = [0 as c_char, ..];
    var p: ptr const c_char = null;
    var s1: [10]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, (39 as c_char), 'f' as c_char, 'g' as c_char, 'h' as c_char, 0 as c_char];
    var e1: [6]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 0 as c_char];
    var s2: [11]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 'G' as c_char, (34 as c_char), 'H' as c_char, 'I' as c_char, 0 as c_char];
    var e2: [8]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 'G' as c_char, 0 as c_char];
    var s3: [11]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, (34 as c_char), 'e' as c_char, (39 as c_char), 'f' as c_char, 'g' as c_char, 'h' as c_char, 0 as c_char];
    var e3: [5]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 0 as c_char];
    var s4: [12]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, (39 as c_char), 'G' as c_char, (34 as c_char), 'H' as c_char, 'I' as c_char, 0 as c_char];
    var e4: [7]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 0 as c_char];
    var s5: [10]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, (64 as c_char), 'g' as c_char, 'h' as c_char, 0 as c_char];
    var e5: [7]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 0 as c_char];
    p = (&s1[0]) as ptr const c_char;
    foo((&p) as ptr ptr const c_char, (&buf[0]) as ptr c_char, true, false);
    if (strcmp(p, (&s1[6]) as ptr const c_char) != 0 || strcmp((&buf[0]) as ptr const c_char, (&e1[0]) as ptr const c_char) != 0) {
        abort();
    }
    p = (&s2[0]) as ptr const c_char;
    foo((&p) as ptr ptr const c_char, (&buf[0]) as ptr c_char, false, true);
    if (strcmp(p, (&s2[8]) as ptr const c_char) != 0 || strcmp((&buf[0]) as ptr const c_char, (&e2[0]) as ptr const c_char) != 0) {
        abort();
    }
    p = (&s3[0]) as ptr const c_char;
    foo((&p) as ptr ptr const c_char, (&buf[0]) as ptr c_char, true, true);
    if (strcmp(p, (&s3[5]) as ptr const c_char) != 0 || strcmp((&buf[0]) as ptr const c_char, (&e3[0]) as ptr const c_char) != 0) {
        abort();
    }
    p = (&s4[0]) as ptr const c_char;
    foo((&p) as ptr ptr const c_char, (&buf[0]) as ptr c_char, true, true);
    if (strcmp(p, (&s4[7]) as ptr const c_char) != 0 || strcmp((&buf[0]) as ptr const c_char, (&e4[0]) as ptr const c_char) != 0) {
        abort();
    }
    p = (&s5[0]) as ptr const c_char;
    foo((&p) as ptr ptr const c_char, (&buf[0]) as ptr c_char, false, false);
    if (strcmp(p, (&s5[7]) as ptr const c_char) != 0 || strcmp((&buf[0]) as ptr const c_char, (&e5[0]) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
