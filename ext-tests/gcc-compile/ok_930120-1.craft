// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930120-1.c
// tags: portable c89 needs-libc
// c-note: the K&R parameters are typed (itype/ptype are implicit
// c-note: int). The function-local unions dw and fw move to file
// c-note: scope as dw_u/fw_u with a named dw_ival struct (local
// c-note: type definitions are not accepted). The anonymous global
// c-note: union is named itolws_u. switch on the c_char modifier
// c-note: becomes match on the widened i32 codes (char literal
// c-note: patterns do not unify). Comma expressions
// c-note: (itolws.L = wx, itolws.I[...]) are sequenced inside
// c-note: unsafe, as are all global reads/writes, union accesses
// c-note: and pointer steps. printf comes from cinclude stdio.h;
// c-note: get/psymoff/printesc/printc/endline/inkdot/iDasm are
// c-note: extern C declarations matching their call shapes.
use io = cinclude("stdio.h");
union itolws_u {
    I: [2]c_short,
    L: c_long,
    C: [4]c_char
}
struct dw_ival {
    i1: i32,
    i2: i32
}
union dw_u {
    dval: f64,
    ival: dw_ival
}
union fw_u {
    fval: f32,
    ival: i32
}
extern "C" {
    fn get(dot: i32, itype: i32) -> c_long;
    fn psymoff(dot: c_long, ptype: i32, fmt: ptr const c_char) -> i32;
    fn printesc(c: i32) -> i32;
    fn printc(c: c_char) -> i32;
    fn endline() -> i32;
    fn inkdot(n: i32) -> c_long;
    fn iDasm(wx: i32, z: c_uint, dot: c_uint) -> i32;
}
var itolws: itolws_u = itolws_u { L: 0 };
var errflg: ptr c_char = null;
var dot: c_long = 0;
var dotinc: c_short = 0;
var expvf: c_long = 0;
fn f(fcount: c_short, ifp: ptr c_char, itype: i32, ptype: i32) -> ptr c_char {
    var w: c_uint = 0;
    var savdot: c_long = 0;
    var wx: c_long = 0;
    var fp: ptr c_char = ifp;
    var c: c_char = 0;
    var modifier: c_char = 0;
    var longpr: c_char = 0;
    var dw: dw_u = dw_u { dval: 0.0 };
    var fw: fw_u = fw_u { fval: 0.0 };
    var gotdot: i32 = 0;
    while (fcount > (0 as c_short)) {
        fp = ifp;
        unsafe {
            c = *fp;
        }
        var lp_bool: bool = (((c >= ('A' as c_char)) && (c <= ('Z' as c_char))) || (c == ('f' as c_char))) || (c == ('4' as c_char)) || (c == ('p' as c_char)) || (c == ('i' as c_char));
        longpr = (lp_bool as i32) as c_char;
        var fpch: c_char = 0;
        unsafe {
            fpch = *fp;
        }
        if ((itype == 0) || (fpch == ('a' as c_char))) {
            var dotv: c_long = 0;
            unsafe {
                dotv = dot;
            }
            wx = dotv;
            w = dotv as c_uint;
        } else {
            gotdot = 1;
            var dotv2: c_long = 0;
            unsafe {
                dotv2 = dot;
            }
            wx = get(dotv2 as i32, itype);
            if (longpr == (0 as c_char)) {
                var wv: c_uint = 0;
                var dotv3: c_long = 0;
                unsafe {
                    dotv3 = dot;
                    itolws.L = wx;
                    wv = itolws.I[(((dotv3 & (3 as c_long)) >> (1 as c_long)) as usize)] as c_uint;
                }
                w = wv;
            }
        }
        if (c == ('F' as c_char)) {
            unsafe {
                dw.ival.i1 = wx as i32;
            }
            if (itype == 0) {
                var ev: c_long = 0;
                unsafe {
                    ev = expvf;
                    dw.ival.i2 = ev as i32;
                }
            }
        }
        unsafe {
            modifier = *fp;
            fp = fp + 1;
        }
        match (modifier as i32) {
            32 | 9 => {
            }
            116 | 84 => {
                io.printf("%T", fcount as i32);
                return fp;
            }
            114 | 82 => {
                io.printf("%M", fcount as i32);
                return fp;
            }
            107 => {
                io.printf("%k", w);
            }
            75 => {
                io.printf("%K", wx);
            }
            97 => {
                var dotv4: c_long = 0;
                unsafe {
                    dotv4 = dot;
                }
                psymoff(dotv4, ptype, ":%16t");
                unsafe {
                    dotinc = 0;
                }
            }
            112 => {
                psymoff(0, ptype, "%16t");
            }
            117 => {
                io.printf("%-8u", w);
            }
            85 => {
                io.printf("%-16U", wx);
            }
            99 | 67 => {
                var chv: c_char = 0;
                var dotv5: c_long = 0;
                unsafe {
                    dotv5 = dot;
                    itolws.L = wx;
                    chv = itolws.C[(dotv5 & (3 as c_long)) as usize];
                }
                if (modifier == ('C' as c_char)) {
                    printesc(chv as i32);
                } else {
                    printc(chv);
                }
                unsafe {
                    dotinc = 1;
                }
            }
            98 => {
                var chv: c_char = 0;
                var dotv6: c_long = 0;
                unsafe {
                    dotv6 = dot;
                    itolws.L = wx;
                    chv = itolws.C[(dotv6 & (3 as c_long)) as usize];
                }
                io.printf("%-8x", chv as i32);
                unsafe {
                    dotinc = 1;
                }
            }
            66 => {
                var chv: c_char = 0;
                var dotv7: c_long = 0;
                unsafe {
                    dotv7 = dot;
                    itolws.L = wx;
                    chv = itolws.C[(dotv7 & (3 as c_long)) as usize];
                }
                io.printf("%-8o", chv as i32);
                unsafe {
                    dotinc = 1;
                }
            }
            115 | 83 => {
                var dotv8: c_long = 0;
                unsafe {
                    dotv8 = dot;
                }
                savdot = dotv8;
                unsafe {
                    dotinc = 1;
                }
                while (true) {
                    var chv: c_char = 0;
                    var dotv9: c_long = 0;
                    var isnull: bool = false;
                    unsafe {
                        dotv9 = dot;
                        itolws.L = wx;
                        chv = itolws.C[(dotv9 & (3 as c_long)) as usize];
                        isnull = errflg == null;
                    }
                    c = chv;
                    if (!((c != (0 as c_char)) && isnull)) {
                        break;
                    }
                    var nd: c_long = inkdot(1);
                    unsafe {
                        dot = nd;
                    }
                    if (modifier == ('S' as c_char)) {
                        printesc(c as i32);
                    } else {
                        printc(c);
                    }
                    endline();
                    var dotv10: c_long = 0;
                    unsafe {
                        dotv10 = dot;
                    }
                    if ((dotv10 & (3 as c_long)) == (0 as c_long)) {
                        wx = get(dotv10 as i32, itype);
                    }
                }
                var dotv11: c_long = 0;
                unsafe {
                    dotv11 = dot;
                    dotinc = ((dotv11 - savdot + 1) as c_short);
                    dot = savdot;
                }
            }
            105 => {
                var dotv12: c_long = 0;
                unsafe {
                    dotv12 = dot;
                }
                if (gotdot != 0) {
                    wx = get((dotv12 & (-4 as c_long)) as i32, itype);
                }
                iDasm(wx as i32, 0, (dotv12 & (-4 as c_long)) as c_uint);
                printc('\n' as c_char);
            }
            102 => {
                unsafe {
                    fw.ival = wx as i32;
                }
                var fv: f32 = 0.0;
                unsafe {
                    fv = fw.fval;
                }
                io.printf("%-16.9f", fv);
                unsafe {
                    dotinc = 4;
                }
            }
            70 => {
                var dv: f64 = 0.0;
                unsafe {
                    dv = dw.dval;
                }
                io.printf("%-32.18F", dv);
                unsafe {
                    dotinc = 8;
                }
            }
            default => {
            }
        }
    }
    return fp;
}
