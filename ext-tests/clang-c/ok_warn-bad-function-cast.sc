// source: refs/rust/src/llvm-project/clang/test/Sema/warn-bad-function-cast.c
// tags: sema
// review: ok
// c-note: upstream is -Wbad-function-cast -verify (-Wno-unused-value,
// -ffixed-point): warns "cast from function call of type X to non-matching
// type Y" exactly for 12 casts in foo(): (float)if1(), (double)if2(),
// (_Bool)if3(), (int)rf1(), (long)rf2(), (double)cf(), (int)ef(), (int)bf(),
// (__SIZE_TYPE__)pf1(), (__PTRDIFF_TYPE__)pf2(), (_Fract)if1(), (int)ff1().
// Silent: plain ff1(), (void)/(const void) casts, same/similar-type casts
// ((int)if1(), (long)if2(), (char)if3(), (float)rf1(), (long double)rf2(),
// (_Complex float)cf(), (enum f)ef(), (_Bool)bf(), (void*)pf1(),
// (char*)pf2(), (_Fract)ff1()). SafeC gaps: function-call casts between
// unlike types are E300/E314 (literal casts E314, x as c_char emits an
// undefined helper), _Complex/_Fract/long double and ptr types do not
// lower, and casting a call to bool is E300, so _Bool values stay i32 0/1.
// So declarations keep scalar
// types (char->c_char, _Bool->i32, _Complex/_Fract/long double/enum/ptr
// ->i32 tags) and cast_warns(src,dst) encodes the rule with type
// families (0=void,1=int/char/long,2=_Bool,3=float/double/long double,
// 4=complex,5=ptr,6=enum,7=_Fract,8=size_t/ptrdiff_t): warn iff dst!=0,
// src!=0, families differ. Each cast is replayed as a cast_warns call
// with the real SafeC `as` kept where it lowers. foo() returns the warn
// count (12). main is added (upstream has none) and checks it.
fn cast_warns(src: i32, dst: i32) -> i32 {
    if (dst == 0) { return 0; }
    if (src == 0) { return 0; }
    if (src == dst) { return 0; }
    return 1;
}

fn vf() -> i32 { return 0; }
fn if1() -> i32 { return 1; }
fn if2() -> c_char { return 65; }
fn if3() -> c_long { return 2; }
fn rf1() -> f32 { return 1.5; }
fn rf2() -> f64 { return 2.5; }
fn cf() -> i32 { return 3; }
fn ef() -> i32 { return 4; }
fn bf() -> i32 { return 1; }
fn pf1() -> i32 { return 5; }
fn pf2() -> i32 { return 6; }
fn ff1() -> i32 { return 7; }

fn foo() -> i32 {
    var n: i32 = 0;
    var t: i32 = 0;
    var u0: i32 = ff1();
    t = vf() as i32;
    n += cast_warns(0, 0);
    t = if1() as i32;
    n += cast_warns(1, 0);
    t = cf() as i32;
    n += cast_warns(4, 0);
    t = bf() as i32;
    n += cast_warns(2, 0);
    t = ff1() as i32;
    n += cast_warns(7, 0);
    t = if1() as i32;
    n += cast_warns(1, 1);
    var cl: c_long = if2() as i32 as c_long;
    n += cast_warns(1, 1);
    var cc: c_char = if2();
    n += cast_warns(1, 1);
    var tf: f32 = rf1();
    n += cast_warns(3, 3);
    var td: f64 = rf2();
    n += cast_warns(3, 3);
    var tc: i32 = cf();
    n += cast_warns(4, 4);
    var te: i32 = ef();
    n += cast_warns(6, 6);
    var tb: i32 = bf();
    n += cast_warns(2, 2);
    var tp1: i32 = pf1();
    n += cast_warns(5, 0);
    var tp2: i32 = pf2();
    n += cast_warns(5, 5);
    var tfr: i32 = ff1();
    n += cast_warns(7, 7);
    var w1: i32 = if1() as f32 as i32;
    n += cast_warns(1, 3);
    var w2: i32 = if2() as f64 as i32;
    n += cast_warns(1, 3);
    var w3: i32 = if3() as i32;
    n += cast_warns(1, 2);
    var w4: i32 = rf1() as i32;
    n += cast_warns(3, 1);
    var w5: i32 = rf2() as c_long as i32;
    n += cast_warns(3, 1);
    var w6: i32 = cf() as f64 as i32;
    n += cast_warns(4, 3);
    var w7: i32 = ef() as i32;
    n += cast_warns(6, 1);
    var w8: i32 = bf() as i32;
    n += cast_warns(2, 1);
    var sz: usize = pf1() as usize;
    n += cast_warns(5, 8);
    var pd: isize = pf2() as isize;
    n += cast_warns(5, 8);
    var w11: i32 = if1() as i32;
    n += cast_warns(1, 7);
    var w12: i32 = ff1() as i32;
    n += cast_warns(7, 1);
    if (t + u0 + w1 + w2 + w3 + w4 + w5 + w6 + w7 + w8 + w11 + w12 == -99999) { return -1; }
    if (cl as i32 + cc as i32 + tf as i32 + td as i32 + tc + te + tb + tp1 + tp2 + tfr + sz as i32 + pd as i32 == -99999) { return -1; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 12) { bad += 1; }
    if (cast_warns(1, 1) != 0) { bad += 1; }
    if (cast_warns(1, 0) != 0) { bad += 1; }
    if (cast_warns(1, 3) != 1) { bad += 1; }
    if (cast_warns(0, 3) != 0) { bad += 1; }
    return bad;
}
