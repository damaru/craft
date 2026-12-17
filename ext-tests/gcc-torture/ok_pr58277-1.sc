// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58277-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the volatile qualifiers are dropped and the empty asm
// c-note: in baz is dropped (a no-op barrier). Global pointer
// c-note: i is renamed ip and j keeps its name; both start null
// c-note: and are set to &e in main inside unsafe (item-level
// c-note: borrowing of a var global is E401). The huge t3 pointer
// c-note: array is spelled out element for element (105 entries,
// c-note: null or &t2) exactly as in C. The uninitialized t2
// c-note: becomes null and t8 becomes a zero array. var globals
// c-note: and pointer derefs are in unsafe blocks.
extern "C" {
    fn abort() -> void;
}
var ga: [2]i32 = [0, 0];
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: ptr i32 = null;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var ip: ptr ptr i32 = null;
var k: i32 = 0;
var l: i32 = 1;
var n: i32 = 0;
var o: i32 = 0;
var p: i32 = 0;
var j: ptr ptr i32 = null;
const mconst: i32 = 0;
var u: c_char = 0;
fn bar() -> i32 {
    unsafe {
        u = 0;
        return mconst;
    }
}
fn baz() -> void {
}
fn foo() -> i32 {
    var t1: i32 = 0;
    unsafe {
        g = bar();
        if (l == 0) {
            while (true) {
                *ip = null;
                var ev: ptr i32 = e;
                *ev = 0;
                o = *ev;
                if (p != 0) {
                    f = 0;
                    return 0;
                }
                while (true) {
                    var t2: ptr i32 = null;
                    var t3: [105]ptr ptr i32 = [
null, null, null, null, null, null,             null, null, null, (&t2) as ptr ptr i32, null, null,             (&t2) as ptr ptr i32, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32, null,             null, null, null, null, null, null,             (&t2) as ptr ptr i32, null, null, null, null, null,             null, null, null, null, null, (&t2) as ptr ptr i32,             null, null, null, null, null, null,             null, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32,             null, null, null, null, null, null,             null, (&t2) as ptr ptr i32, null, null, null, (&t2) as ptr ptr i32,             null, null, null, (&t2) as ptr ptr i32, null, (&t2) as ptr ptr i32,             null, null, (&t2) as ptr ptr i32, null, null, null,             null, null, (&t2) as ptr ptr i32, null, null, null,             null, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32, null, null, null,             null, (&t2) as ptr ptr i32, null, null, null, null,             null, null, null, (&t2) as ptr ptr i32, null, null,             null, null, null, (&t2) as ptr ptr i32, null, null,             null, (&t2) as ptr ptr i32, (&t2) as ptr ptr i32];
                    var t4: [1]ptr ptr ptr i32 = [(&t3[0]) as ptr ptr ptr i32];
                    var t4v: ptr ptr ptr i32 = t4[0];
                    if (t4v != null) {
                        **ip = 0;
                    }
                    if (**j != 0) {
                        break;
                    }
                    u = 0;
                }
                *ip = *j;
                t1 = 0;
                while (t1 < 5) {
                    *ip = *j;
                    t1 += 1;
                }
                h += 1;
            }
        }
        *j = null;
        return 1;
    }
}
fn main() -> i32 {
    var t5: i32 = 0;
    unsafe {
        ga[0] = 1;
        ip = (&e) as ptr ptr i32;
        j = (&e) as ptr ptr i32;
        var t6: [6]ptr i32 = [(&d) as ptr i32, (&d) as ptr i32, null, null, null, null];
        n = 1;
        while (n != 0) {
            if (foo() != 0) {
                var t7: [1]ptr i32 = [null];
                d = 0;
                while ((u as i32) < 1) {
                    *ip = *j;
                    u = ((u as i32) + 1) as c_char;
                }
                *ip = null;
                *ip = null;
                var t8: [5]i32 = [0, 0, 0, 0, 0];
                *ip = (&t8[0]) as ptr i32;
                var t9: ptr ptr i32 = (&t6[0]) as ptr ptr i32;
                var t10: ptr ptr ptr i32 = (&t9) as ptr ptr ptr i32;
                *t10 = (&t7[0]) as ptr ptr i32;
            }
            n -= 1;
        }
        u = 0;
        while (b != 0) {
            t5 = 0;
            while (t5 < 10) {
                c = ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(c as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)];
                t5 += 1;
            }
            b += 1;
        }
        baz();
        if (ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(u as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] == 0) {
            abort();
        }
        return 0;
    }
}
