// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr67506.c
// tags: portable c89 needs-libc
// c-note: integer maps to c_long and byte to c_uchar. The anonymous
// c-note: label-table entry struct gets the name label_entry. extern stderr
// c-note: has no extern-data form (TI-43) and cinclude stdio exposes no
// c-note: stderr object (TI-49), so it is a defined var global of a dummy
// c-note: _IO_FILE type, copied out inside unsafe before the call. The
// c-note: register keyword is dropped. The c++ and ai++ loop tests are
// c-note: sequenced through the old value with a tail break for the do-while
// c-note: shape. The newline is spelled as the c_char code 10.
type integer = c_long;
type byte = c_uchar;
struct _IO_FILE {
    x: i32
}
struct label_entry {
    cc: c_short,
    rr: integer
}
extern "C" {
    fn _IO_putc(ch: c_char, f: ptr _IO_FILE) -> i32;
}
var stderr_global: ptr _IO_FILE = null;
var nl: c_short = 0;
var tfmfilearray: ptr byte = null;
var charbase: integer = 0 as integer;
var ligkernbase: integer = 0 as integer;
var charsonline: c_uchar = 0;
var c: c_short = 0;
var r: c_ushort = 0 as c_ushort;
var labeltable: [259]label_entry = [label_entry { cc: 0, rr: 0 }, ..];
var sortptr: c_short = 0;
var activity: [32511]c_uchar = [0, ..];
var ai: integer = 0 as integer;
var acti: integer = 0 as integer;
fn mainbody() -> void {
    var for_end: integer = 0 as integer;
    var cval: integer = 0 as integer;
    unsafe {
        cval = c as integer;
    }
    if (cval <= for_end) {
        while (true) {
            var hit: bool = false;
            unsafe {
                var p1: ptr byte = tfmfilearray + 1001;
                var idx: usize = (((4 as integer) * (charbase + (c as integer))) + (2 as integer)) as usize;
                hit = (((p1[idx] as integer) % 4) == 1);
            }
            if (hit) {
                var rv: c_ushort = 0 as c_ushort;
                var nlv: c_short = 0;
                unsafe {
                    rv = r;
                    nlv = nl;
                }
                if ((rv as integer) < (nlv as integer)) {
                } else {
                    while (true) {
                        var cond: bool = false;
                        unsafe {
                            cond = labeltable[sortptr as usize].rr > (r as integer);
                        }
                        if (!cond) {
                            break;
                        }
                        unsafe {
                            labeltable[((sortptr as integer) + (1 as integer)) as usize] = labeltable[sortptr as usize];
                        }
                    }
                }
            }
            var cont: bool = false;
            unsafe {
                cont = (c as integer) < for_end;
                c = (c + (1 as c_short)) as c_short;
            }
            if (!cont) {
                break;
            }
        }
    }
    var aiv: integer = 0 as integer;
    unsafe {
        aiv = ai;
    }
    if (aiv <= for_end) {
        while (true) {
            var act: c_uchar = 0;
            unsafe {
                act = activity[ai as usize];
            }
            if (act == (2 as c_uchar)) {
                unsafe {
                    var p2: ptr byte = tfmfilearray + 1001;
                    var idx2: usize = ((4 as integer) * (ligkernbase + ai)) as usize;
                    r = p2[idx2] as c_ushort;
                }
                var rv2: integer = 0 as integer;
                var nlv2: c_short = 0;
                unsafe {
                    rv2 = r as integer;
                    nlv2 = nl;
                }
                if (rv2 < 128) {
                    unsafe {
                        r = (((r as integer) + ai) + (1 as integer)) as c_ushort;
                    }
                    var rv3: integer = 0 as integer;
                    unsafe {
                        rv3 = r as integer;
                    }
                    if (rv3 >= (nlv2 as integer)) {
                        var chon: c_uchar = 0;
                        unsafe {
                            chon = charsonline;
                        }
                        if (chon > (0 as c_uchar)) {
                            var sf: ptr _IO_FILE = null;
                            unsafe {
                                sf = stderr_global;
                            }
                            _IO_putc(10 as c_char, sf);
                        }
                    }
                }
            }
            var cont2: bool = false;
            unsafe {
                cont2 = ai < for_end;
                ai = ai + (1 as integer);
            }
            if (!cont2) {
                break;
            }
        }
    }
}
