// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83222.c
// tags: portable c89
// c-note: the const double globals whose initializers cast a are made
// c-note: var globals: a float cast initializer is rejected in a const
// c-note: item, while a var initializer referencing const a checks. The
// c-note: static const locals in foo stay const.
const a: c_char = 0x42;
var b: f64 = (a as f64);
var c: f64 = (a as f64);
var d: f64 = (a as f64);
var e: f64 = (a as f64);
var f: f64 = (1 as f64) + (a as f64);
var g: f64 = (1 as f64) + (a as f64);
var h: f64 = (1 as f64) + (a as f64);
var i: f64 = (1 as f64) + (a as f64);
var j: [4]f64 = [(a as f64), (a as f64), (1 as f64) + (a as f64), (1 as f64) + (a as f64)];
fn foo() -> void {
    const k: f64 = (a as f64);
    const l: f64 = (a as f64);
    const m: f64 = (1 as f64) + (a as f64);
    const n: f64 = (1 as f64) + (a as f64);
}
