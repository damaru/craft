// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010408-1.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters, with var s
// c-note: (stepped and reassigned). The forward struct auser declaration
// c-note: is dropped and a placeholder field stands in; the extern
// c-note: globals windows/wtab/comms become zero-initialised var globals
// c-note: read inside unsafe. The do-while(0) is dropped. The switch on
// c-note: *s becomes an if/else chain on a snapshot char (char literal
// c-note: patterns do not unify with c_char); all *s reads, pointer steps
// c-note: and the (struct win *)1 cast are sequenced inside unsafe, and
// c-note: "#?" becomes a local c_char array for the recursive call.
struct win {
    w_next: ptr win,
}
struct comm {
    name: ptr c_char,
    flags: i32,
}
struct auser {
    dummy_field: i32,
}
var windows: ptr win = null;
var wtab: ptr ptr win = null;
var comms: ptr comm = null;
extern "C" {
    fn WindowByNoN(s: ptr c_char) -> c_int;
    fn FindCommnr(s: ptr c_char) -> c_int;
    fn AclSetPermCmd(u: ptr auser, mode: ptr c_char, c: ptr comm) -> c_int;
    fn AclSetPermWin(uu: ptr auser, u: ptr auser, mode: ptr c_char, w: ptr win) -> c_int;
}
fn AclSetPerm(uu: ptr auser, u: ptr auser, mode: ptr c_char, var s: ptr c_char) -> i32 {
    while true {
        var sc: c_char = 0 as c_char;
        unsafe {
            sc = *s;
        }
        if (sc == (0 as c_char)) {
            break;
        }
        if (sc == '*' as c_char) {
            var qarr: [3]c_char = ['#' as c_char, '?' as c_char, 0];
            return AclSetPerm(uu, u, mode, (&qarr[0]) as ptr c_char);
        } else if (sc == '#' as c_char) {
            if (uu != null) {
                var one_w: ptr win = null;
                unsafe {
                    one_w = (1 as usize) as ptr win;
                }
                AclSetPermWin(uu, u, mode, one_w);
            } else {
                var w: ptr win = null;
                unsafe {
                    w = windows;
                }
                while (w != null) {
                    AclSetPermWin(null, u, mode, w);
                    var nxt: ptr win = null;
                    unsafe {
                        nxt = (*w).w_next;
                    }
                    w = nxt;
                }
            }
            unsafe {
                s = s + 1;
            }
        } else if (sc == '?' as c_char) {
            if (uu != null) {
                AclSetPermWin(uu, u, mode, null);
            } else {
                for (var i: i32 = 0; i <= 174; i += 1) {
                    var cp: ptr comm = null;
                    unsafe {
                        var carr: ptr comm = comms;
                        cp = carr + (i as usize);
                    }
                    AclSetPermCmd(u, mode, cp);
                }
            }
            unsafe {
                s = s + 1;
            }
        } else {
            var p: ptr c_char = s;
            var pc: c_char = 0 as c_char;
            unsafe {
                pc = *p;
            }
            while (pc != (0 as c_char) && pc != (' ' as c_char) && pc != ('\t' as c_char) && pc != (',' as c_char)) {
                unsafe {
                    p = p + 1;
                    pc = *p;
                }
            }
            var ch: c_char = 0 as c_char;
            unsafe {
                ch = *p;
            }
            if (ch != (0 as c_char)) {
                unsafe {
                    *p = 0 as c_char;
                    p = p + 1;
                }
            }
            var fcr: i32 = FindCommnr(s) as i32;
            if (fcr != -1) {
                var cp2: ptr comm = null;
                unsafe {
                    var carr2: ptr comm = comms;
                    cp2 = carr2 + (fcr as usize);
                }
                AclSetPermCmd(u, mode, cp2);
            } else {
                var wcr: i32 = WindowByNoN(s) as i32;
                var wt: ptr win = null;
                var have: bool = false;
                if (wcr >= 0) {
                    unsafe {
                        var wtarr: ptr ptr win = wtab;
                        wt = wtarr[wcr as usize];
                    }
                    have = wt != null;
                }
                if (have) {
                    AclSetPermWin(null, u, mode, wt);
                } else {
                    return -1;
                }
            }
            if (ch != (0 as c_char)) {
                unsafe {
                    var pm: ptr c_char = p;
                    pm = pm - 1;
                    *pm = ch;
                }
            }
            s = p;
        }
    }
    return 0;
}