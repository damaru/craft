// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr86528.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone dropped. __builtin_alloca(len +
// c-note: sizeof appended) becomes a fixed [64]c_char local buffer
// c-note: (the sole call passes length 9); __builtin_memcpy/strcpy/
// c-note: strcmp are rewritten as explicit byte loops; the static
// c-note: appended array becomes a local [4]c_char; test is
// c-note: renamed test_fn because test is reserved in SafeC.
extern "C" {
    fn abort() -> void;
}
fn test_fn(data: ptr c_char, len: usize) -> void {
    var buf: [64]c_char = [0, ..];
    var app: [4]c_char = ['/' as c_char, '.' as c_char, '/' as c_char, 0];
    var dp: ptr c_char = data;
    var last: c_char = 0;
    unsafe {
        last = dp[len - 1];
    }
    var idx: usize = 0;
    if (last == ('/' as c_char)) {
        idx = 1;
    }
    for (var i: usize = 0; i < len; i += 1) {
        var ch: c_char = 0;
        unsafe {
            ch = dp[i];
        }
        buf[i] = ch;
    }
    var j: usize = idx;
    var k: usize = len;
    while (app[j] != (0 as c_char)) {
        buf[k] = app[j];
        j += 1;
        k += 1;
    }
    buf[k] = 0;
    var exp: [12]c_char = ['t' as c_char, 'e' as c_char, 's' as c_char, 't' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '/' as c_char, '.' as c_char, '/' as c_char, 0];
    for (var m: usize = 0; m < 12; m += 1) {
        if (buf[m] != exp[m]) {
            abort();
        }
    }
}
fn main() -> i32 {
    var arg: [10]c_char = ['t' as c_char, 'e' as c_char, 's' as c_char, 't' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '/' as c_char, 0];
    var ln: usize = 0;
    while (arg[ln] != (0 as c_char)) {
        ln += 1;
    }
    test_fn((&arg[0]) as ptr c_char, ln);
    return 0;
}
