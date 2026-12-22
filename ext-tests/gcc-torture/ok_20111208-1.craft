// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20111208-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: noinline/noclone/nothrow/nonnull/pure dropped. __SIZE_TYPE__/__INT16/_32
// c-note: map to usize/c_short/i32. switch + goto unpack_integer becomes an
// c-note: if/else chain on the type char (renamed typec, reserved). memcpy into
// c-note: the unions rewritten as byte loops; union reads in unsafe. strlen is
// c-note: declared in an extern block. The octal-escape string literal becomes a
// c-note: c_char array of the same bytes (128,1,255,254,29,192 as signed chars).
// c-note: Loop exit on pp < pend is checked inside unsafe with a flag.
type int16_t = c_short;
type int32_t = i32;
union unpack2 { i: c_short, a: [2]c_char }
union unpack4 { i: i32, a: [4]c_char }
var ga: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
fn do_something(item: i32) -> void {
    unsafe {
        ga = item;
    }
    return;
}
fn pack_unpack(s: ptr c_char, p: ptr c_char) -> i32 {
    var sp: ptr c_char = s;
    var pp: ptr c_char = p;
    var send: ptr c_char = null;
    var pend: ptr c_char = null;
    unsafe {
        send = sp + strlen(sp as ptr const c_char);
        pend = pp + strlen(pp as ptr const c_char);
    }
    var cont: i32 = 1;
    while (cont != 0) {
        unsafe {
            if (pp >= pend) {
                cont = 0;
            }
        }
        if (cont == 0) {
            break;
        }
        var typec: i32 = 0;
        var integer_size: i32 = 0;
        unsafe {
            typec = (*pp) as i32;
            pp = pp + 1;
        }
        if (typec == ('s' as i32)) {
            integer_size = 2;
        } else if (typec == ('l' as i32)) {
            integer_size = 4;
        }
        if (integer_size == 2) {
            var v2: unpack2 = unpack2 { i: 0 as c_short, a: [0 as c_char, ..] };
            unsafe {
                var k: usize = 0;
                while (k < 2 as usize) {
                    v2.a[k] = sp[k];
                    k += 1;
                }
                sp = sp + 2;
                do_something((v2.i) as i32);
            }
        } else if (integer_size == 4) {
            var v4: unpack4 = unpack4 { i: 0, a: [0 as c_char, ..] };
            unsafe {
                var k4: usize = 0;
                while (k4 < 4 as usize) {
                    v4.a[k4] = sp[k4];
                    k4 += 1;
                }
                sp = sp + 4;
                do_something((v4.i) as i32);
            }
        }
    }
    unsafe {
        return ((*sp) as i32);
    }
}
fn main() -> i32 {
    var packed: [7]c_char = [(0 - 128) as c_char, 1 as c_char, (0 - 1) as c_char, (0 - 2) as c_char, 29 as c_char, (0 - 64) as c_char, 0 as c_char];
    var fmt: [3]c_char = ['s' as c_char, 'l' as c_char, 0];
    var n: i32 = pack_unpack((&packed[0]) as ptr c_char, (&fmt[0]) as ptr c_char);
    if (n != 0) {
        abort();
    }
    return 0;
}
