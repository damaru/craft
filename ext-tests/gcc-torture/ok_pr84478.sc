// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr84478.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __attribute__((noipa)) dropped; the A/B/C/D string macros in
// c-note: poolfilearr are expanded by hand: A = "x", B is the three
// c-note: strings "xxx", "xxxxx", "xxxxx", C is B ten times, D is C ten
// c-note: times, and the array is "mu", "", D, C seven times, B three
// c-note: times (B repeated 173 times in all), then null; the distinct
// c-note: strings become const c_char arrays and the char* array becomes
// c-note: a ptr const c_char array; __builtin_strlen becomes a plain
// c-note: strlen extern call, __builtin_malloc a malloc extern call and
// c-note: __builtin_free is dropped (no free spelling); the asm memory
// c-note: barrier and volatile are dropped; globals are in unsafe.
// c-note: poolfilearr is zero-filled and filled in main (a global
// c-note: pointer-array initializer does not lower yet);
const s_mu: [3]c_char = [109, 117, 0];
const s_empty: [1]c_char = [0];
const s_3: [4]c_char = [120, 120, 120, 0];
const s_5: [6]c_char = [120, 120, 120, 120, 120, 0];
var poolptr: c_long = 0 as c_long;
var strpool: ptr c_char = null;
var poolfilearr: [522]ptr const c_char = [null, ..];
extern "C" {
    fn abort() -> void;
    fn malloc(n: usize) -> ptr void;
    fn strlen(s: ptr const c_char) -> usize;
}
fn makestring() -> c_long {
    return 1 as c_long;
}
fn loadpoolstrings(spare_size: c_long) -> c_long {
    unsafe {
        var g: c_long = 0 as c_long;
        var i1: i32 = 0;
        var j: i32 = 0;
        var sptr: ptr const c_char = null;
        while (true) {
            sptr = poolfilearr[j as usize];
            j += 1;
            if (sptr == null) {
                break;
            }
            var len1: i32 = strlen(sptr) as i32;
            i1 += len1;
            if ((i1 as c_long) >= spare_size) {
                return 0 as c_long;
            }
            var rem: i32 = len1;
            while (rem > 0) {
                rem -= 1;
                strpool[poolptr as usize] = *sptr;
                poolptr = poolptr + (1 as c_long);
                sptr = sptr + 1;
            }
            g = makestring();
        }
        return g;
    }
}
fn main() -> i32 {
    unsafe {
        strpool = (malloc(4000 as usize) as ptr c_char);
        poolfilearr[0] = (&s_mu[0]) as ptr const c_char;
        poolfilearr[1] = (&s_empty[0]) as ptr const c_char;
        var ridx: i32 = 2;
        var rep: i32 = 0;
        while (rep < 173) {
            poolfilearr[ridx as usize] = (&s_3[0]) as ptr const c_char;
            ridx += 1;
            poolfilearr[ridx as usize] = (&s_5[0]) as ptr const c_char;
            ridx += 1;
            poolfilearr[ridx as usize] = (&s_5[0]) as ptr const c_char;
            ridx += 1;
            rep += 1;
        }
        poolfilearr[ridx as usize] = null;
        if (strpool == null) {
            return 0;
        }
        var rv: c_long = loadpoolstrings(4000 as c_long);
        if (rv == (0 as c_long) - (1 as c_long)) {
            rv = 0 as c_long;
        }
    }
    return 0;
}
