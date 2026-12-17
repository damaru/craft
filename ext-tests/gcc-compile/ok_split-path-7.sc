// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-7.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: extern globals are defined var globals read in
// c-note: unsafe (extern data has no SafeC form), renamed with
// c-note: a _g suffix. register is dropped; ind, viazero and
// c-note: cp are read uninitialised in C and are
// c-note: zero/null-initialised here. for loops whose test
// c-note: pre-decrements i are rewritten as while loops with
// c-note: the decrement sequenced first. Pointer-to-int
// c-note: casts of word/strip keep the (int) cast form.
// c-note: __builtin_strcmp becomes cinclude string.h strcmp
// c-note: (incidental builtin), computed only when the C
// c-note: short-circuit reaches it. linit falls off the end
// c-note: in C, so return 0 is added.
use st = cinclude("string.h");
struct _reent {
}
type ichar_t = c_uchar;
struct dent {
    word: ptr c_char
}
struct flagent {
    strip: ptr ichar_t,
    affix: ptr ichar_t,
    stripl: c_short,
    affl: c_short
}
union ptr_union {
    fp: ptr flagptr,
    ent: ptr flagent
}
struct flagptr {
    pu: ptr_union,
    numents: i32
}
struct hashheader {
}
var hashtbl_g: ptr dent = null;
var hashstrings_g: ptr c_char = null;
var hashsize_g: i32 = 0;
var nodictflag_g: i32 = 0;
var numsflags_g: i32 = 0;
var numpflags_g: i32 = 0;
var pflaglist_g: ptr flagent = null;
var sflaglist_g: ptr flagent = null;
fn linit() -> i32 {
    var i: i32 = 0;
    var dp: ptr dent = null;
    var entry: ptr flagent = null;
    var ind: ptr flagptr = null;
    var viazero: i32 = 0;
    var cp: ptr ichar_t = null;
    var nodict: i32 = 0;
    unsafe {
        nodict = nodictflag_g;
    }
    if (nodict == 0) {
        unsafe {
            i = hashsize_g;
            dp = hashtbl_g;
        }
        while (true) {
            unsafe {
                i = i - 1;
            }
            if (!(i >= 0)) {
                break;
            }
            var w: ptr c_char = null;
            unsafe {
                w = (*dp).word;
            }
            var is_minus1: bool = false;
            unsafe {
                var minus1: ptr c_char = ((0 as usize) - (1 as usize)) as ptr c_char;
                is_minus1 = (w == minus1);
            }
            if (is_minus1) {
                unsafe {
                    (*dp).word = null;
                }
            } else {
                unsafe {
                    var hs: ptr c_char = hashstrings_g;
                    (*dp).word = hs + ((w as i32) as usize);
                }
            }
            unsafe {
                dp = dp + (1 as usize);
            }
        }
    }
    unsafe {
        i = (numsflags_g + numpflags_g);
        entry = sflaglist_g;
    }
    while (true) {
        unsafe {
            i = i - 1;
        }
        if (!(i >= 0)) {
            break;
        }
        var sl: c_short = 0;
        unsafe {
            sl = (*entry).stripl;
        }
        if (sl != (0 as c_short)) {
            unsafe {
                var hs2: ptr c_char = hashstrings_g;
                var strip_p: ptr ichar_t = (*entry).strip;
                (*entry).strip = (hs2 + ((strip_p as i32) as usize)) as ptr ichar_t;
            }
        } else {
            unsafe {
                (*entry).affix = null;
            }
        }
        unsafe {
            entry = entry + (1 as usize);
        }
    }
    unsafe {
        i = numsflags_g;
        entry = sflaglist_g;
    }
    while (i > 0) {
        var affl: c_short = 0;
        unsafe {
            affl = (*entry).affl;
        }
        if (affl == (0 as c_short)) {
            var fp_null: bool = false;
            unsafe {
                fp_null = ((*ind).pu.fp == null);
            }
            if (fp_null) {
            }
        }
        unsafe {
            i = i - 1;
            entry = entry + (1 as usize);
        }
    }
    unsafe {
        i = numpflags_g;
        entry = pflaglist_g;
    }
    while (i > 0) {
        var affl2: c_short = 0;
        unsafe {
            affl2 = (*entry).affl;
        }
        if (affl2 == (0 as c_short)) {
            while (true) {
                var cond: bool = false;
                unsafe {
                    cond = (((*ind).numents == 0) && ((*ind).pu.fp != null));
                }
                if (!cond) {
                    break;
                }
                var cv: ichar_t = 0;
                unsafe {
                    cv = *cp;
                }
                if (cv == (0 as ichar_t)) {
                }
            }
        }
        var via: i32 = viazero;
        var num: i32 = 0;
        var aff1: ptr ichar_t = null;
        var aff2: ptr ichar_t = null;
        unsafe {
            num = (*ind).numents;
            aff1 = (*entry).affix;
            var entp: ptr flagent = (*ind).pu.ent;
            aff2 = (*entp).affix;
        }
        if (via == 0 && num >= 4) {
            var a1: ptr const c_char = null;
            var a2: ptr const c_char = null;
            unsafe {
                a1 = aff1 as ptr const c_char;
                a2 = aff2 as ptr const c_char;
            }
            var cmp: c_int = st.strcmp(a1, a2);
            if (cmp != (0 as c_int)) {
            }
        }
        unsafe {
            i = i - 1;
            entry = entry + (1 as usize);
        }
    }
    return 0;
}