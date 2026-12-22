// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20121107-1.c
// tags: portable c89 gcc-ext
// c-note: the anonymous enum gets the name enum_e and B is written
// c-note: qualified. The nested ternary chains (including the GNU
// c-note: ?: omitted-middle forms) become else-if chains over locals
// c-note: read from the var globals inside unsafe. The second chain
// c-note: mixes int and double, so it is computed in f64.
enum enum_e {
    B
}
const a: enum_e = enum_e.B;
const k: i32 = 0;
var x: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var i: i32 = 0;
var j: f64 = 0.0;
fn fn1() -> void {
    var gv: i32 = 0;
    var cv: i32 = 0;
    var dv: i32 = 0;
    var ev: i32 = 0;
    var fv: i32 = 0;
    var iv: i32 = 0;
    var xv: i32 = 0;
    var jv: f64 = 0.0;
    unsafe {
        gv = g;
        cv = c;
        dv = d;
        ev = e;
        fv = f;
        iv = i;
        xv = x;
        jv = j;
    }
    var av: i32 = 0;
    match (a) {
        enum_e.B => { av = 0; }
    }
    var first: i32 = 0;
    if (gv != 0) {
        first = cv;
    } else if (gv != 0) {
        first = fv;
    } else if (gv != 0) {
        first = ev;
    } else if (gv != 0) {
        first = iv;
    } else if (gv != 0) {
        first = fv;
    } else if (gv != 0) {
        first = ev;
    } else if (gv != 0) {
        first = dv;
    } else {
        first = xv;
    }
    var second: f64 = 0.0;
    if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = jv;
    } else if (av != 0) {
        second = av as f64;
    } else if (0 != 0) {
        second = 0.0;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = av as f64;
    } else if (av != 0) {
        second = k as f64;
    } else if (av != 0) {
        second = av as f64;
    } else {
        second = xv as f64;
    }
    var sum: f64 = (first as f64) + second;
    unsafe {
        h = sum as i32;
    }
}
