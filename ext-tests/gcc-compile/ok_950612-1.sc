// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950612-1.c
// tags: portable c89 needs-libc
// c-note: K&R definition normalised (pc is a var ptr c_short because
// c-note: the body steps it); the implicit-int return gains a return
// c-note: 0. The switch on (INSN)*pc++ is sequenced as a read-and-step
// c-note: into an i32 code matched on the enum member values 0..11
// c-note: (casting a non-member short to INSN is E314). Pointer reads,
// c-note: steps and stack pushes/pops are sequenced inside unsafe.
// c-note: printf is declared extern variadic. 0xffffffff is composed
// c-note: as 65535 * 65536 + 65535 in c_ulonglong (E313).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> i32;
}
fn f(var pc: ptr c_short) -> i32 {
    var stack: [16]c_longlong = [0, ..];
    var sp: ptr c_longlong = null;
    unsafe {
        sp = ((&stack[15]) as ptr c_longlong) + 1;
    }
    var acc: c_longlong = 0;
    var masku: c_ulonglong = 65535;
    masku = ((masku << 16) | 65535);
    while (true) {
        var code: i32 = 0;
        unsafe {
            code = (*pc) as i32;
            pc = pc + 1;
        }
        match (code) {
            0 => {
                unsafe {
                    sp = sp - 1;
                    *sp = acc;
                }
                var v0: c_short = 0;
                unsafe {
                    v0 = *pc;
                    pc = pc + 1;
                }
                acc = ((v0 as c_longlong) << 32);
            }
            1 => {
                var a64s: c_ulonglong = acc as c_ulonglong;
                var bit: i32 = ((((a64s & masku) & ((1 as c_ulonglong) << 31)) != (0 as c_ulonglong)) as i32);
                return ((acc >> 32) as i32) + bit;
            }
            2 => {
                var v2: c_short = 0;
                unsafe {
                    v2 = *pc;
                    pc = pc + 1;
                }
                acc += ((v2 as c_longlong) << 32);
            }
            3 => {
                var v3: c_longlong = 0;
                unsafe {
                    v3 = *sp;
                    sp = sp + 1;
                }
                acc = v3 + acc;
            }
            4 => {
                var v4: c_short = 0;
                unsafe {
                    v4 = *pc;
                    pc = pc + 1;
                }
                acc -= ((v4 as c_longlong) << 32);
            }
            5 => {
                var v5: c_longlong = 0;
                unsafe {
                    v5 = *sp;
                    sp = sp + 1;
                }
                acc = v5 - acc;
            }
            6 => {
                var v6: c_short = 0;
                unsafe {
                    v6 = *pc;
                    pc = pc + 1;
                }
                acc *= (v6 as c_longlong);
            }
            7 => {
                var aux: c_longlong = 0;
                var minus: c_uchar = 0;
                unsafe {
                    aux = *sp;
                    sp = sp + 1;
                }
                if (aux < 0) {
                    minus = (~minus);
                    aux = -aux;
                }
                if (acc < 0) {
                    minus = (~minus);
                    acc = -acc;
                }
                var a64m: c_ulonglong = acc as c_ulonglong;
                var x64m: c_ulonglong = aux as c_ulonglong;
                var alo: c_ulonglong = a64m & masku;
                var ahi: c_ulonglong = a64m >> 32;
                var xlo: c_ulonglong = x64m & masku;
                var xhi: c_ulonglong = x64m >> 32;
                var term: c_ulonglong = (((alo * xlo) >> 32) + ((ahi * xlo) + alo + xhi) + ((ahi * xhi) << 32));
                acc = term as c_longlong;
                if (minus != (0 as c_uchar)) {
                    acc = -acc;
                }
            }
            8 => {
                var aux8: c_short = 0;
                unsafe {
                    aux8 = *pc;
                    pc = pc + 1;
                }
                acc = ((acc + ((aux8 as c_longlong) / 2)) / (aux8 as c_longlong));
            }
            9 => {
                var aux: c_longlong = 0;
                var minus: c_uchar = 0;
                unsafe {
                    aux = *sp;
                    sp = sp + 1;
                }
                if (aux < 0) {
                    minus = (~minus);
                    aux = -aux;
                }
                if (acc < 0) {
                    minus = (~minus);
                    acc = -acc;
                }
                var a64: c_ulonglong = acc as c_ulonglong;
                var x64: c_ulonglong = aux as c_ulonglong;
                if (a64 == (0 as c_ulonglong)) {
                    var maxu: c_ulonglong = (0 as c_ulonglong) - 1;
                    acc = (maxu / 2) as c_longlong;
                } else if ((a64 & masku) == (0 as c_ulonglong)) {
                    acc = (x64 / (a64 >> 32)) as c_longlong;
                } else if ((a64 >> 32) == (0 as c_ulonglong)) {
                    var q1: c_ulonglong = (x64 / a64) << 32;
                    var r1: c_ulonglong = ((x64 % a64) << 32) / a64;
                    acc = (q1 + r1) as c_longlong;
                } else {
                    var shift: c_uchar = 32 as c_uchar;
                    var hi: c_ulong = (a64 >> 32) as c_ulong;
                    while (true) {
                        var hit: bool = (hi & ((1 as c_ulong) << ((shift as i32) - 1))) != (0 as c_ulong);
                        if (hit) {
                            break;
                        }
                        shift = (((shift as i32) - 1) as c_uchar);
                        if (shift == (0 as c_uchar)) {
                            break;
                        }
                    }
                    printf("shift = %d\n", shift as i32);
                    var sh: i32 = shift as i32;
                    var q2: c_ulonglong = (x64 / a64) << 32;
                    var rem: c_ulonglong = (x64 % a64) << (32 - sh);
                    var half: c_ulonglong = (a64 >> sh) / 2;
                    var inner: c_ulonglong = (rem + half) / (a64 >> sh);
                    acc = (q2 + inner) as c_longlong;
                }
                if (minus != (0 as c_uchar)) {
                    acc = -acc;
                }
            }
            10 => {
                acc += 1;
            }
            11 => {
                acc -= 1;
            }
            default => { }
        }
        printf("%08lx.%08lx\n", ((acc as c_ulonglong) >> 32) as c_long, ((acc as c_ulonglong) & masku) as c_long);
    }
    return 0;
}
