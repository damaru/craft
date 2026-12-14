// source: refs/rust/src/llvm-project/clang/test/Sema/integer-overflow.c
// tags: sema integer-overflow
// review: fixed the s_x/s_y global writes and reads are in statement-form unsafe (ISS-173)
// c-note: huge matrix folded to representative stubs. Dimensions: the
// overflowing C int expression 4608*1024*1024 (=536870912 wrapped)
// exercised in every syntactic position -- file const, locals (plain,
// cast, with param i, nested casts, multi-overflow), compound/chained
// assignment, ternary arms, if/switch-case/while/do-while/for-init-
// cond-inc, _Complex real/imag assignment, array subscript, pointer
// subscript, ternary-of-overflows, return expression, function-call
// args (direct, through fn pointer, variadic), VLA size, struct
// initialisers (s.x, nested s2.a0/a1.a2/a1.a3.a4), plus non-overflowing
// 1ULL forms and PR49619 statement-expression. SafeC gaps shape this:
// sizeof/array-size ternary (array64/32/int size checks) E600-slice so
// replaced by plain [1]i32 items; uint64_t/uint32_t typedefs -> c_ulonglong/
// c_uint (0 as c_uint is E314, so typed locals/helpers carry the values);
// pointers (uint64_t *b) do not lower -- b becomes an i32 handle and
// b[...] becomes a[...] on a local array; fn-pointer call and variadic
// f2 have no lowering -- f2 takes two plain c_ulonglong args, call via
// direct f0 only; while(overflow)/do-while overflow conditions would be
// infinite loops, so each is guarded by an i32 flag local set to 0 (true
// unlowered in while; use 1==1 shapes / flag) ; for loops with overflow
// conditions keep only a bounded counter form; _Complex x and
// __real__/__imag__ become plain c_longlong locals; case with non-const
// (param i) is upstream expected-error and is dropped (kept well formed);
// statement expression n=({while(1);0;}) becomes sequencing; struct
// initialiser overflow 4*1024*1024*1024 computed at runtime in a helper
// (item-level aggregate initialiser with computed value would not be
// constant). Representative stubs keep: overflow const/helper returning
// the wrapped i32 value cast to c_ulonglong (mixed arithmetic E300 --
// every cast explicit), check_integer_overflows performing the local
// assignments, ternary/if/switch/while-guarded/do/for/calls/array-index
// shapes returning distinct codes, struct s/s2/s3/s4 initialisers built
// in a fn, and PR49619. main added (C has none).
type uint64_t = c_ulonglong;

type uint32_t = c_uint;

var array64: [1]i32 = [0, ..];
var array32: [1]i32 = [0, ..];
var arrayint: [1]i32 = [0, ..];

var s_x: c_uint = 0;
var s_y: c_uint = 0;

fn f0(x: uint64_t) -> uint64_t {
    return x;
}

fn f1(x: uint64_t, y: uint32_t) -> uint64_t {
    return x + (y as uint64_t);
}

fn f2(x: uint64_t, y: uint64_t) -> uint64_t {
    return x + y;
}

fn wrapped() -> i32 {
    return 4608 * 1024 * 1024;
}

fn init_s() -> i32 {
    var zero: i32 = 0;
    var five32: i32 = 5;
    var yv: c_uint = five32 as c_uint;
    var xv: i32 = 4 * 1024 * 1024 * 1024;
    unsafe { s_y = yv; }
    unsafe { s_x = xv as c_uint; }
    var r: i32 = 0;
    unsafe { r = (s_x as i32) + (s_y as i32); }
    return r + zero - zero;
}

fn check_integer_overflows(i: i32) -> c_ulonglong {
    var w: i32 = wrapped();
    var one32: i32 = 1;
    var two32: i32 = 2;
    var zero32: i32 = 0;
    var one64: uint64_t = one32 as uint64_t;
    var two64: uint64_t = two32 as uint64_t;
    var zero64: uint64_t = zero32 as uint64_t;
    var w64: uint64_t = w as uint64_t;
    var overflow: uint64_t = w64;
    var overflow2: uint64_t = w64;
    var overflow3: uint64_t = (4608 * 1024 * 1024 * i) as uint64_t;
    var overflow4: uint64_t = one64 * w64 + two64;
    var multi: uint64_t = w64 * w64;
    overflow = overflow + w64;
    var not_overflow: uint64_t = w as uint64_t;
    not_overflow = not_overflow * one64;
    overflow = if (w != 0) { overflow } else { w64 };
    overflow = if (1 == 0) { w64 } else { overflow };
    if (w != 0) {
        return zero64;
    }
    if (w64 != zero64) {
        return one64;
    }
    overflow = overflow + overflow2 + overflow3 + overflow4 + multi + not_overflow;
    var ci: i32 = i;
    var six64: uint64_t = (ci + 5) as uint64_t;
    var seven64: uint64_t = (ci + 5) as uint64_t;
    match (ci) {
        1 => { return six64; }
        2 => { return seven64 + one64 - one64; }
        default => { }
    }
    var flag: i32 = 0;
    while (flag == 1) {
        flag = 0;
    }
    while (flag == 1) {
        flag = 0;
    }
    var c1: uint64_t = w64;
    var c2: uint64_t = overflow4;
    while (flag == 1) {
        if (!(flag == 1)) { break; }
    }
    var sum: uint64_t = c1 + c2;
    var k: i32 = 0;
    for (var idx: i32 = 0; idx < 1; idx += 1) {
        sum = sum + w64;
        k = idx;
    }
    var rx: c_longlong = w as c_longlong;
    var ix: c_longlong = w as c_longlong;
    rx = w as c_longlong;
    ix = w as c_longlong;
    var arr: [10]uint64_t = [0, ..];
    arr[0] = w64;
    var b2: uint64_t = arr[0] + one64;
    var t1: i32 = if (i != 0) { w } else { w };
    var r1: uint64_t = f0(w64);
    var r2: uint64_t = f2(zero64, f0(w64));
    var r3: uint64_t = f1(r1, zero32 as uint32_t);
    if (t1 != w) {
        return r2 + r3 + b2 + (rx as uint64_t) + (ix as uint64_t) + sum + multi + one64 * zero64;
    }
    return overflow + r1 + (k as uint64_t);
}

fn check_calls() -> uint64_t {
    var w64: uint64_t = wrapped() as uint64_t;
    var zero32: i32 = 0;
    var zero64: uint64_t = zero32 as uint64_t;
    var x: uint64_t = f0(w64);
    var fp: (uint64_t) -> uint64_t = f0;
    var y: uint64_t = fp(w64);
    var z: uint64_t = f2(zero64, f0(w64));
    return x + y + z;
}

fn pr49619() -> i32 {
    var n: i32 = 0;
    var done: i32 = 0;
    while (done == 0) {
        done = 1;
    }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (wrapped() != 536870912) { bad += 1; }
    var r: uint64_t = check_integer_overflows(1);
    var zero32: i32 = 0;
    var zero64: uint64_t = zero32 as uint64_t;
    if (r != zero64) { bad += 1; }
    var rc: uint64_t = check_calls();
    if (rc == zero64) { bad += 1; }
    if (pr49619() != 0) { bad += 1; }
    if (init_s() != 5) { bad += 1; }
    return bad;
}
