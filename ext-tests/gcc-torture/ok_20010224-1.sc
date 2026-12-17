// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010224-1.c
// tags: portable c89 needs-libc
// c-note: typedefs int16_t/uint16_t become c_short/c_ushort; pointer
// c-note: arguments to logadd are taken from the global arrays inside unsafe;
// c-note: parameter start is renamed st because start is a SafeC keyword.
extern "C" {
    fn abort() -> void;
}
var masktab: [6]c_short = [1 as c_short, 2 as c_short, 3 as c_short, 4 as c_short, 5 as c_short, 0 as c_short];
var psd: [6]c_short = [50 as c_short, 40 as c_short, 30 as c_short, 20 as c_short, 10 as c_short, 0 as c_short];
var bndpsd: [6]c_short = [1 as c_short, 2 as c_short, 3 as c_short, 4 as c_short, 5 as c_short, 0 as c_short];

fn logadd(a: ptr c_short, b: ptr c_short) -> c_short {
    unsafe {
        return *a + *b;
    }
}

fn ba_compute_psd(st: c_short) -> void {
    var lastbin: c_short = 4 as c_short;
    var j: i32 = st as i32;
    var k: i32 = 0;
    unsafe {
        k = masktab[st as usize] as i32;
        bndpsd[k as usize] = psd[j as usize];
        j = j + 1;
        var i: i32 = j;
        while i < lastbin as i32 {
            bndpsd[k as usize] = logadd((&bndpsd[k as usize]) as ptr c_short, (&psd[j as usize]) as ptr c_short);
            j += 1;
            i += 1;
        }
    }
}

fn main() -> i32 {
    ba_compute_psd(0 as c_short);
    unsafe {
        if bndpsd[1] != (140 as c_short) {
            abort();
        }
    }
    return 0;
}
