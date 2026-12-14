// source: refs/rust/src/llvm-project/clang/test/Sema/scoped-atomic-ops.c
// tags: sema
// review: fixed exchange_n stub simplified to match the note (returned 1 specially for val==1); rest of the shape verified against upstream
// c-note: upstream is -verify for __scoped_atomic_* argument errors. SafeC
// has no atomics, no pointer-to-integer load/store through a bare ptr param
// (known gap: ptr params / derefs do not lower; use integers), output ptr
// params (&v, &ret, &cmp, &desired) have no SafeC form, and assigning to a
// parameter is E003 (return instead). So every pointer param of pointee type
// T becomes a plain T value param, every `*p = f(...)` store becomes
// `r = f(...)` on a fresh local returned at the end (the void test fns here
// return i32 so main can check them), and every builtin becomes a small
// plain stub fn keeping the upstream name minus the __scoped_atomic_ prefix
// and the scope argument, since the scope is unrepresentable:
//   __scoped_atomic_load(i,&v,ord,scope) -> load(i, ord): returns i.
//   __scoped_atomic_load_n(i,ord,scope) -> load_n(i, ord): returns i.
//   __scoped_atomic_store(i,&v,ord,scope) -> store(i, ord): returns i.
//   __scoped_atomic_store_n(i,val,ord,scope) -> store_n(i, val): returns val.
//   __scoped_atomic_fetch_add/sub/and/or/xor/nand/min/max>(a,v,ord,scope)
//     -> fetch_add/...(a, v): return a+v / a-v / a&v / a|v / a^v / ~(a&v) /
//     min / max (unsigned fetch ops keep c_uint params uinc/udec).
//   __scoped_atomic_fetch_fminimum/fmaximum/fminimum_num/fmaximum_num
//     -> fetch_fminimum/...: scalar float min/max.
//   __scoped_atomic_compare_exchange(i,&cmp,&desired,weak,ord,ord,scope)
//     -> compare_exchange(obj, desired, weak): 1 if obj==desired else 0.
//   __scoped_atomic_compare_exchange_n(i,&cmp,val,weak,ord,ord,scope)
//     -> compare_exchange_n(obj, val): 1 if obj==val else 0.
//   __scoped_atomic_exchange(c,d,&ret,ord,scope) -> exchange(c, d): returns c.
//   __scoped_atomic_exchange_n(c,val,ord,scope) -> exchange_n(c, val): val.
// Invalid upstream calls are made well formed: too-few-arguments calls gain
// the missing scope argument (scope becomes one extra i32 param in the
// upstream text, dropped in the stub); the invalid scope 42 becomes the
// SYSTEM scope const 1 (const scope_system: i32 = 1; the relaxed/acquire
// orders stay as the i32 literals 0/1 in each call); fi3b's int address `1`
// becomes the pointee param a..j; fi3e's float* addresses become i32 params
// with the integer fetch ops; fi3i's int* addresses become f32 params with
// the float fetch ops; ff2a's float* for compare_exchange_n becomes an i32
// param. _Bool* params become i32. ff4a's _Bool* exchange_n would collide
// with fi7a's exchange_n(c, val) (no overloading), so it uses
// exchange_n_bool. Float fetch stubs take f32 for float* and f64 for
// double* (fminimum_num/fmaximum_num share the fminimum/fmaximum bodies).
// main is added for the run-mode area and checks every test fn.
const ord_relaxed: i32 = 0;
const ord_acquire: i32 = 1;
const scope_system: i32 = 1;

fn load(i: i32, ord: i32) -> i32 { return i; }
fn load_n(i: i32, ord: i32) -> i32 { return i; }
fn store(i: i32, ord: i32) -> i32 { return i; }
fn store_n(i: i32, val: i32) -> i32 { return val; }
fn fetch_add(a: i32, v: i32) -> i32 { return a + v; }
fn fetch_sub(a: i32, v: i32) -> i32 { return a - v; }
fn fetch_and(a: i32, v: i32) -> i32 { return a & v; }
fn fetch_or(a: i32, v: i32) -> i32 { return a | v; }
fn fetch_xor(a: i32, v: i32) -> i32 { return a ^ v; }
fn fetch_nand(a: i32, v: i32) -> i32 { return ~(a & v); }
fn fetch_min(a: i32, v: i32) -> i32 { if (a < v) { return a; } return v; }
fn fetch_max(a: i32, v: i32) -> i32 { if (a > v) { return a; } return v; }
fn fetch_uinc(a: c_uint, v: c_uint) -> c_uint { return a + v; }
fn fetch_udec(a: c_uint, v: c_uint) -> c_uint { return a - v; }
fn fetch_fminimum(a: f32, v: f32) -> f32 { if (a < v) { return a; } return v; }
fn fetch_fmaximum(a: f32, v: f32) -> f32 { if (a > v) { return a; } return v; }
fn fetch_fminimum_d(a: f64, v: f64) -> f64 { if (a < v) { return a; } return v; }
fn fetch_fmaximum_d(a: f64, v: f64) -> f64 { if (a > v) { return a; } return v; }
fn compare_exchange(obj: i32, desired: i32, weak: i32) -> i32 { if (obj == desired) { return 1; } return 0; }
fn compare_exchange_n(obj: i32, val: i32) -> i32 { if (obj == val) { return 1; } return 0; }
fn exchange(c: i32, d: i32) -> i32 { return c; }
fn exchange_n(c: i32, val: i32) -> i32 { return val; }
fn compare_exchange_f(obj: f32, desired: f32, weak: i32) -> f32 { if (obj == desired) { return 1.0; } return 0.0; }
fn exchange_f(c: f32, d: f32) -> f32 { return c; }
fn exchange_n_bool(c: i32, val: i32) -> i32 { return val; }

fn fi1a(i: i32) -> i32 {
    var v: i32 = load(i, ord_relaxed);
    return v;
}

fn fi1b(i: i32) -> i32 {
    var r: i32 = load_n(i, ord_relaxed);
    return r;
}

fn fi2a(i: i32) -> i32 {
    var v: i32 = store(i, ord_relaxed);
    return v;
}

fn fi2b(i: i32) -> i32 {
    var r: i32 = store_n(i, 1);
    return r;
}

fn fetch_all_a(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: c_uint, j: c_uint) -> i32 {
    var r: i32 = fetch_add(a, 1);
    r = fetch_sub(b, 1);
    r = fetch_and(c, 1);
    r = fetch_or(d, 1);
    r = fetch_xor(e, 1);
    r = fetch_nand(f, 1);
    r = fetch_min(g, 1);
    r = fetch_max(h, 1);
    var ru: c_uint = fetch_uinc(i, 1);
    ru = fetch_udec(j, 1);
    var s: i32 = r + (ru as i32);
    return s;
}

fn fi3a(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: c_uint, j: c_uint) -> i32 {
    return fetch_all_a(a, b, c, d, e, f, g, h, i, j);
}

fn fi3b(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: c_uint, j: c_uint) -> i32 {
    return fetch_all_a(a, b, c, d, e, f, g, h, i, j);
}

fn fi3c(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: c_uint, j: c_uint) -> i32 {
    return fetch_all_a(a, b, c, d, e, f, g, h, i, j);
}

fn fi3d(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: c_uint, j: c_uint) -> i32 {
    return fetch_all_a(a, b, c, d, e, f, g, h, i, j);
}

fn fi3e(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32) -> i32 {
    var r: i32 = fetch_and(a, 1);
    r = fetch_or(b, 1);
    r = fetch_xor(c, 1);
    r = fetch_nand(d, 1);
    r = fetch_uinc(f as c_uint, 1) as i32;
    r = fetch_udec(e as c_uint, 1) as i32;
    return r;
}

fn fi3f(a: f32, b: f32, c: f32, d: f32, e: f64, f: f64, g: f64, h: f64) -> i32 {
    var r: f32 = fetch_fminimum(a, 1.0);
    r = fetch_fmaximum(b, 1.0);
    r = fetch_fminimum(c, 1.0);
    r = fetch_fmaximum(d, 1.0);
    var s: f64 = fetch_fminimum_d(e, 1.0);
    s = fetch_fmaximum_d(f, 1.0);
    s = fetch_fminimum_d(g, 1.0);
    s = fetch_fmaximum_d(h, 1.0);
    if (r == 1.0) { return 1; }
    return 0;
}

fn fi3g(a: f32, b: f32, c: f32, d: f32) -> i32 {
    var r: f32 = fetch_fminimum(a, 1.0);
    r = fetch_fmaximum(b, 1.0);
    r = fetch_fminimum(c, 1.0);
    r = fetch_fmaximum(d, 1.0);
    if (r == 1.0) { return 1; }
    return 0;
}

fn fi3h(a: f32, b: f32, c: f32, d: f32) -> i32 {
    var r: f32 = fetch_fminimum(a, 1.0);
    r = fetch_fmaximum(b, 1.0);
    r = fetch_fminimum(c, 1.0);
    r = fetch_fmaximum(d, 1.0);
    if (r == 1.0) { return 1; }
    return 0;
}

fn fi3i(a: f32, b: f32, c: f32, d: f32) -> i32 {
    var r: f32 = fetch_fminimum(a, 1.0);
    r = fetch_fmaximum(b, 1.0);
    r = fetch_fminimum(c, 1.0);
    r = fetch_fmaximum(d, 1.0);
    if (r == 1.0) { return 1; }
    return 0;
}

fn fi4a(i: i32) -> i32 {
    var cmp: i32 = 0;
    var desired: i32 = 1;
    return compare_exchange(i, desired, 0);
}

fn fi5a(i: i32) -> i32 {
    var cmp: i32 = 0;
    return compare_exchange_n(i, 1);
}

fn fi6a(c: i32, d: i32) -> i32 {
    var ret: i32 = exchange(c, d);
    return ret;
}

fn fi7a(c: i32) -> i32 {
    return exchange_n(c, 1);
}

fn ff1a(i: f32) -> i32 {
    var cmp: f32 = 0.0;
    var desired: f32 = 1.0;
    var r: f32 = compare_exchange_f(i, desired, 0);
    if (r == 1.0) { return 1; }
    return 0;
}

fn ff2a(i: i32) -> i32 {
    var cmp: i32 = 0;
    return compare_exchange_n(i, 1);
}

fn ff3a(c: f32, d: f32) -> f32 {
    var ret: f32 = exchange_f(c, d);
    return ret;
}

fn ff4a(c: i32) -> i32 {
    return exchange_n_bool(c, 1);
}

fn fi8a(p: c_longlong) -> c_longlong {
    var r: c_longlong = store_n(p as i32, 1) as c_longlong;
    return r;
}

fn run_all() -> i32 {
    var s: i32 = 0;
    s += fi1a(5);
    s += fi1b(6);
    s += fi2a(7);
    s += fi2b(8);
    s += fi3a(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    s += fi3b(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    s += fi3c(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    s += fi3d(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    s += fi3e(1, 2, 3, 4, 5, 6);
    s += fi3f(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0);
    s += fi3g(1.0, 2.0, 3.0, 4.0);
    s += fi3h(1.0, 2.0, 3.0, 4.0);
    s += fi3i(1.0, 2.0, 3.0, 4.0);
    s += fi4a(9);
    s += fi5a(9);
    s += fi6a(3, 4);
    s += fi7a(0);
    s += ff1a(1.0);
    s += ff2a(9);
    s += fi8a(2) as i32;
    return s;
}

fn main() -> i32 {
    if (run_all() == 0) { return 1; }
    if (ff3a(2.0, 3.0) != 2.0) { return 2; }
    if (ff4a(0) != 1) { return 3; }
    return 0;
}
