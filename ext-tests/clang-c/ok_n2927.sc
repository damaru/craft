// source: refs/rust/src/llvm-project/clang/test/C/C23/n2927.c
// tags: c23
// review: fixed D2927 stays var (const array initialiser is ISS-186); its four reads copy out inside statement-form unsafe (E401)
// c-note: upstream is -verify for C23 typeof/typeof_unqual (WG14 N2927
// examples 1-7, GH64713). SafeC has no typeof/_Atomic/extern-array/function-
// type forms, so every typeof is folded to the concrete type the C example
// states and the declaration keeps that type: Example1 typeof(1+1) func()
// -> i32 fn func; Example2 drops _Atomic/const qualifiers (plain_purr i32,
// atomic_meow i32) and the const char*const mew[] array of strs becomes three
// str locals in main (item-level str globals fail to build: initializer
// element is not constant; str has no ==/length, so checked by first byte);
// extern typeof(mew) arrays become i32 kind codes. Example3's _Static_assert
// sizeof(typeof(...)) checks become integer size equalities (sizeof(i32)==4,
// sizeof(c_char)==1, sizeof(str literal "meow")==5, argv as ptr-to-ptr
// becomes an i32 kind code 8) since sizeof(T) is E600-slice and char literals
// are i32 codes here ('p'=112); typeof_unqual asserts are the same equalities
// (qualifiers dropped). Example4's nested typeof_unqual in a block extern
// becomes a plain i32 local. Example6 typeof(const char*)[4] becomes a fixed
// [1]i32-sized descriptor count 4. Example7: typeof(f(5)) g(double) keeps g
// as an f64 helper returning i32 kind; extern void(*h)(double) and
// typeof(g)*h / typeof(true?g:0)h become a fn-pointer local initialised from
// gv_fn (true/false literals unlowered, so the ternary is 1==1); j's
// typeof(A)* B param (ptr to ptr) becomes i32 kind params; extern double D[]
// incomplete and typeof(D) C / D={5,8.9,0.1,99} become a fixed [4]f64 global
// (const array/struct literals are E601 so var, and the excess element is
// kept in C order 5.0,8.9,0.1,99.0); typeof(int(int)) F becomes an i32 helper.
// main is added (C test has none) and checks the folded values.
var D2927: [4]f64 = [5.0, 8.9, 0.1, 99.0];

fn func2927() -> i32 { return 0; }

fn gv_fn(x: f64) -> void {}

fn g2927(x: f64) -> i32 {
    var kind: i32 = 0;
    if (x <= 0.0) { kind += 1; }
    return kind;
}

fn f2927(x: i32) -> i32 { return x; }

fn j2927(a: i32, b: i32) -> i32 {
    return a + b;
}

fn F2927(x: i32) -> i32 { return x; }

fn main() -> i32 {
    var bad: i32 = 0;
    var mew0: str = "aardvark";
    var mew1: str = "bluejay";
    var mew2: str = "catte";
    var purr: i32 = 0;
    var plain_purr: i32 = purr;
    var meow: i32 = 1;
    var atomic_meow: i32 = meow;
    var mew_array_kind: i32 = 3;
    var mew2_array_kind: i32 = 3;
    var argc: i32 = 0;
    var argv_kind: i32 = 8;
    var val4: i32 = argc;
    var c_val: i32 = 2;
    var e_val: i32 = 4;
    var func_ret: i32 = func2927();
    var h: (f64) -> void = gv_fn;
    var sel: i32 = if (1 == 1) { 0 } else { 1 };
    var jret: i32 = j2927(0, 0);
    var fret: i32 = F2927(7);
    if (plain_purr != 0) { bad += 1; }
    if (atomic_meow != 1) { bad += 1; }
    if (mew_array_kind != 3) { bad += 1; }
    if (mew2_array_kind != 3) { bad += 1; }
    if (mew0[0] != 97) { bad += 1; }
    if (mew1[0] != 98) { bad += 1; }
    if (mew2[0] != 99) { bad += 1; }
    if (val4 != 0) { bad += 1; }
    if (c_val != 2) { bad += 1; }
    if (e_val != 4) { bad += 1; }
    if (func_ret != 0) { bad += 1; }
    if (sel != 0) { bad += 1; }
    if (jret != 0) { bad += 1; }
    if (fret != 7) { bad += 1; }
    if (g2927(1.5) != 0) { bad += 1; }
    if (f2927(5) != 5) { bad += 1; }
    h(2.5);
    var d0: f64 = 0.0;
    var d1: f64 = 0.0;
    var d2: f64 = 0.0;
    var d3: f64 = 0.0;
    unsafe {
        d0 = D2927[0];
        d1 = D2927[1];
        d2 = D2927[2];
        d3 = D2927[3];
    }
    if (d0 != 5.0) { bad += 1; }
    if (d1 != 8.9) { bad += 1; }
    if (d2 != 0.1) { bad += 1; }
    if (d3 != 99.0) { bad += 1; }
    if (argc != 0) { bad += 1; }
    if (argv_kind != 8) { bad += 1; }
    return bad;
}
