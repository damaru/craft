// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920726-1.c
// tags: portable c89 needs-cpp needs-libc gcc-ext
// c-note: va_list/va_arg rewritten for the concrete two-int calls (a0/a1
// c-note: selected by an index counter). __builtin_strlen/strcmp become
// c-note: strlen/strcmp. Pointer indexing and arithmetic are in unsafe.
// c-note: The format string is a c_char array because a str literal does
// c-note: not coerce to a SafeC fn ptr const c_char parameter.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn strlen(s: ptr const c_char) -> usize;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
struct spurious { anumber: i32 }
fn first(buf: ptr c_char, fmt: ptr const c_char, a0: i32, a1: i32) -> i32 {
    var dummy: i32 = 0;
    var bp: ptr c_char = null;
    var idx: i32 = 0;
    var posi: usize = 0;
    unsafe {
        bp = buf;
        while (fmt[posi] != 0 as c_char) {
            if (fmt[posi] == 'i' as c_char) {
                var number: i32 = 0;
                if (idx == 0) { number = a0; } else { number = a1; }
                idx += 1;
                var r: c_int = sprintf(bp, "%d", number);
                bp = bp + strlen(bp);
            } else {
                *bp = fmt[posi];
                bp = bp + 1;
            }
            posi += 1;
        }
        *bp = 0 as c_char;
    }
    return dummy;
}
fn second(buf: ptr c_char, fmt: ptr const c_char, a0: i32, a1: i32) -> spurious {
    var dummy: spurious = spurious { anumber: 0 };
    var bp: ptr c_char = null;
    var idx: i32 = 0;
    var posi: usize = 0;
    unsafe {
        bp = buf;
        while (fmt[posi] != 0 as c_char) {
            if (fmt[posi] == 'i' as c_char) {
                var number: i32 = 0;
                if (idx == 0) { number = a0; } else { number = a1; }
                idx += 1;
                var r: c_int = sprintf(bp, "%d", number);
                bp = bp + strlen(bp);
            } else {
                *bp = fmt[posi];
                bp = bp + 1;
            }
            posi += 1;
        }
        *bp = 0 as c_char;
    }
    return dummy;
}
fn main() -> i32 {
    var buf1: [100]c_char = [0, ..];
    var buf2: [100]c_char = [0, ..];
    var fmta: [5]c_char = ['i' as c_char, ' ' as c_char, 'i' as c_char, ' ' as c_char, 0];
    var d1: i32 = first((&buf1[0]) as ptr c_char, (&fmta[0]) as ptr const c_char, 5, 20);
    var d2: spurious = second((&buf2[0]) as ptr c_char, (&fmta[0]) as ptr const c_char, 5, 20);
    var c1: c_int = strcmp("5 20 ", (&buf1[0]) as ptr const c_char);
    var c2: c_int = strcmp("5 20 ", (&buf2[0]) as ptr const c_char);
    if (c1 != 0 || c2 != 0) { abort(); }
    exit(0);
    return 0;
}
