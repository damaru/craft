// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920302-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: computed goto (&&x/&&y/&&z label addresses, goto *(base+*ip++))
// c-note: becomes integer label codes 0/1/2 with a match dispatch loop;
// c-note: optab[i] = tab[i] - base becomes the code i itself; *bp++ and
// c-note: *ip++ are sequenced; K&R execute(ip) register parameter is
// c-note: normalized; __builtin_strcmp becomes strcmp on a c_char array
// c-note: literal; var globals optab/buf/p are accessed in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
var optab: [5]c_short = [0, ..];
var buf: [10]c_char = [0, ..];
var p: [5]c_short = [0, ..];
fn execute(var ip: ptr c_short) -> void {
    unsafe {
        if (ip == null) {
            for (var i2: i32 = 0; i2 < 3; i2 += 1) {
                optab[i2] = i2 as c_short;
            }
            return;
        }
    }
    var bp: ptr c_char = null;
    unsafe {
        bp = (&buf[0]) as ptr c_char;
    }
    var code: i32 = 0;
    while (true) {
        match (code) {
            0 => {
                unsafe {
                    *bp = 'x' as c_char;
                    bp = bp + 1;
                    code = (*ip) as i32;
                    ip = ip + 1;
                }
            }
            1 => {
                unsafe {
                    *bp = 'y' as c_char;
                    bp = bp + 1;
                    code = (*ip) as i32;
                    ip = ip + 1;
                }
            }
            2 => {
                unsafe {
                    *bp = 'z' as c_char;
                    bp = bp + 1;
                    *bp = 0;
                }
                return;
            }
            default => { return; }
        }
    }
}
fn main() -> i32 {
    execute(null);
    unsafe {
        p[0] = optab[1];
        p[1] = optab[0];
        p[2] = optab[1];
        p[3] = optab[2];
    }
    var pp: ptr c_short = null;
    unsafe {
        pp = (&p[0]) as ptr c_short;
    }
    execute(pp);
    var lit: [6]c_char = ['x' as c_char, 'y' as c_char, 'x' as c_char, 'y' as c_char, 'z' as c_char, 0];
    unsafe {
        if (strcmp((&buf[0]) as ptr const c_char, (&lit[0]) as ptr const c_char) != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
