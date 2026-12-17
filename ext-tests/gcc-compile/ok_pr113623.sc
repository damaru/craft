// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113623.c
// tags: portable c89
// c-note: The Duff-device maze in foo (case labels interleaved with
// c-note: ifs and nested switches, with fall-through) is flattened to
// c-note: goto labels inside one unsafe block: each switch dispatch
// c-note: becomes an if-chain on the indexed char, each guard-if jumps
// c-note: to the next label or to the section exit, and the case 7 to
// c-note: case 8 fall-through is the lab8 label. Deeper guard failures
// c-note: exit to labret (return 0). Params c/d are renamed cc/dd
// c-note: (globals c/d exist); global as is renamed as_g (SafeC
// c-note: keyword); struct tags get _s suffixes.
struct A_s { a: ptr c_char, b: c_long }
enum anon_cd { C, D }
struct E_s { c: ptr A_s, d: ptr A_s }
enum anon_g { F }
enum anon_h { H }
struct B_s { e: ptr A_s, f: ptr A_s, g: ptr A_s, h: ptr A_s, i: c_char }
var j: B_s = B_s { e: null, f: null, g: null, h: null, i: 0 };
var k: i32 = 0;
var l: i32 = 0;
var m: i32 = 0;
var n: i32 = 0;
var o: i32 = 0;
var p: i32 = 0;
var q: i32 = 0;
var r: i32 = 0;
var s: i32 = 0;
var t: i32 = 0;
var u: i32 = 0;
var v: i32 = 0;
var w: i32 = 0;
var x: i32 = 0;
var y: i32 = 0;
var z: i32 = 0;
var aa: i32 = 0;
var ab: i32 = 0;
var ac: i32 = 0;
var ad: i32 = 0;
var ae: i32 = 0;
var af: i32 = 0;
var ag: i32 = 0;
var ah: i32 = 0;
var ai: i32 = 0;
var aj: i32 = 0;
var ak: i32 = 0;
var al: i32 = 0;
var am: i32 = 0;
var an: i32 = 0;
var ao: i32 = 0;
var ap: i32 = 0;
var aq: E_s = E_s { c: null, d: null };
var ar: anon_g = anon_g.F;
var as_g: anon_h = anon_h.H;
var at: c_char = 0;
extern "C" {
    fn bar() -> void;
}
fn foo(cc: ptr c_char, dd: c_long) -> i32 {
    unsafe {
        var cv6: i32 = 0;
        var cv7: i32 = 0;
        var cv8: i32 = 0;
        var cv9: i32 = 0;
        var cv0: i32 = 0;
        var cv1: i32 = 0;
        var cv2: i32 = 0;
        var cv3: i32 = 0;
        var cv4: i32 = 0;
        var cv5: i32 = 0;
        if (dd == 7) {
            goto lab7;
        }
        if (dd == 8) {
            goto lab8;
        }
        goto labret;
    lab7:
        cv6 = cc[(6 as usize)] as i32;
        if (cv6 == 100) { goto lab_d6; }
        if (cv6 == 104) { goto lab_h6; }
        if (cv6 == 114) { goto lab_r6; }
        if (cv6 == 115) { goto lab_s6; }
        goto lab8;
    lab_d6:
        if (ao != 0) { goto lab_h6; }
        goto lab8;
    lab_h6:
        if (an != 0) { goto lab_r6; }
        goto lab8;
    lab_r6:
        if (am != 0) { goto lab_s6; }
        goto lab8;
    lab_s6:
        if (al != 0) {
            if (ak != 0) { return (anon_cd.C as i32); }
        }
        goto lab8;
    lab8:
        cv7 = cc[(7 as usize)] as i32;
        if (cv7 == 101) { goto lab_e7; }
        if (cv7 == 104) { goto lab_h7; }
        if (cv7 == 110) { goto lab_n7; }
        if (cv7 == 121) { goto lab_y7; }
        if (cv7 == 9) { goto lab9; }
        goto labret;
    lab_e7:
        if (aj != 0) { goto lab_h7; }
        goto labret;
    lab_h7:
        if (ai != 0) { goto lab_n7; }
        goto labret;
    lab_n7:
        if (ah != 0) { goto lab_y7; }
        goto labret;
    lab_y7:
        if (ag != 0) { goto lab9; }
        goto labret;
    lab9:
        cv8 = cc[(8 as usize)] as i32;
        if (cv8 == 108) { goto lab_c9; }
        if (cv8 == 0) { goto lab_c9; }
        goto labret;
    lab_c9:
        cv9 = cc[(9 as usize)] as i32;
        if (cv9 == 101) { goto lab_e9; }
        if (cv9 == 110) { goto lab_n9; }
        if (cv9 == 116) { goto lab_t9; }
        if (cv9 == 121) { goto lab_y9; }
        if (cv9 == 1) { goto lab_c0; }
        goto labret;
    lab_e9:
        if (af != 0) {
            if (ae != 0) { goto lab_n9; }
        }
        goto labret;
    lab_n9:
        if (ad != 0) { goto lab_t9; }
        goto labret;
    lab_t9:
        if (ac != 0) { goto lab_y9; }
        goto labret;
    lab_y9:
        if (ab != 0) { goto lab_c0; }
        goto labret;
    lab_c0:
        cv0 = cc[(0 as usize)] as i32;
        if (cv0 == 114) { goto lab_c1; }
        if (cv0 == 2) { goto lab_c1; }
        goto labret;
    lab_c1:
        cv1 = cc[(1 as usize)] as i32;
        if (cv1 == 101) { goto lab_c2; }
        if (cv1 == 3) { goto lab_c2; }
        goto labret;
    lab_c2:
        cv2 = cc[(2 as usize)] as i32;
        if (cv2 == 100) { goto lab_d2; }
        if (cv2 == 101) { goto lab_e2; }
        if (cv2 == 104) { goto lab_h2; }
        if (cv2 == 108) { goto lab_l2; }
        if (cv2 == 110) { goto lab_n2; }
        if (cv2 == 115) { goto lab_s2; }
        if (cv2 == 4) { goto lab_c3; }
        goto labret;
    lab_d2:
        if (aa != 0) { goto lab_e2; }
        goto labret;
    lab_e2:
        if (z != 0) { goto lab_h2; }
        goto labret;
    lab_h2:
        if (y != 0) { goto lab_l2; }
        goto labret;
    lab_l2:
        if (x != 0) { goto lab_n2; }
        goto labret;
    lab_n2:
        if (w != 0) { goto lab_s2; }
        goto labret;
    lab_s2:
        if (v != 0) { goto lab_c3; }
        goto labret;
    lab_c3:
        cv3 = cc[(3 as usize)] as i32;
        if (cv3 == 104) { goto lab_h3; }
        if (cv3 == 116) { goto lab_t3; }
        if (cv3 == 5) { goto lab_c4; }
        goto labret;
    lab_h3:
        if (u != 0) { goto lab_t3; }
        goto labret;
    lab_t3:
        if (t != 0) { goto lab_c4; }
        goto labret;
    lab_c4:
        cv4 = cc[(4 as usize)] as i32;
        if (cv4 == 101) { goto lab_e4; }
        if (cv4 == 103) { goto lab_g4; }
        if (cv4 == 6) { goto lab_c5; }
        goto labret;
    lab_e4:
        if (s != 0) { goto lab_g4; }
        goto labret;
    lab_g4:
        if (r != 0) { goto lab_c5; }
        goto labret;
    lab_c5:
        cv5 = cc[(5 as usize)] as i32;
        if (cv5 == 101) { goto lab_e5; }
        if (cv5 == 103) { goto lab_g5; }
        if (cv5 == 110) { goto lab_n5; }
        if (cv5 == 7) { goto lab_c6b; }
        goto labret;
    lab_e5:
        if (q != 0) {
            if (p != 0) { goto lab_g5; }
        }
        goto labret;
    lab_g5:
        if (o != 0) { goto lab_n5; }
        goto labret;
    lab_n5:
        if (n != 0) {
            if (m != 0) { goto lab_c6b; }
        }
        goto labret;
    lab_c6b:
        cv6 = cc[(6 as usize)] as i32;
        if (cv6 == 101) { goto lab_e6b; }
        if (cv6 == 103) { goto lab_g6b; }
        goto labret;
    lab_e6b:
        if (l != 0) { goto lab_g6b; }
        goto labret;
    lab_g6b:
        if (k != 0) { return (anon_cd.D as i32); }
        goto labret;
    labret:
        return 0;
    }
    return 0;
}
fn baz(x: ptr B_s) -> i32 {
    unsafe {
        aq.c = (*x).e;
        aq.d = (*x).f;
    }
    var ea: ptr c_char = null;
    var eb: c_long = 0;
    unsafe {
        var eptr: ptr A_s = (*x).e;
        ea = (*eptr).a;
        eb = (*eptr).b;
    }
    var apv: i32 = foo(ea, eb);
    unsafe {
        ap = apv;
    }
    var xi: i32 = 0;
    unsafe {
        xi = (*x).i as i32;
    }
    if (xi != 0) {
        bar();
    }
    unsafe {
        var ac2: ptr A_s = aq.c;
        var ad2: ptr A_s = aq.d;
        (*x).g = ac2;
        (*x).h = ad2;
    }
    return 0;
}
fn qux() -> void {
    while (true) {
        var atv: i32 = 0;
        unsafe {
            atv = at as i32;
        }
        if (atv == 0) {
            break;
        }
        var asv: anon_h = anon_h.H;
        unsafe {
            asv = as_g;
        }
        match (asv) {
            anon_h.H => {
                var jp: ptr B_s = null;
                unsafe {
                    jp = (&j) as ptr B_s;
                }
                baz(jp);
                unsafe {
                    var jf: ptr A_s = j.f;
                    (*jf).b = 0;
                }
                var arv: i32 = 0;
                unsafe {
                    arv = ar as i32;
                }
                if (arv != 0) {
                    baz(jp);
                }
            }
        }
    }
}
