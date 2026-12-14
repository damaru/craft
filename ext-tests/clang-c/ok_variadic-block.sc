// source: refs/rust/src/llvm-project/clang/test/Sema/variadic-block.c
// tags: sema blocks
// review: ok
// c-note: upstream (expected-no-diagnostics) defines a Clang block literal
//   ^long(const char *, ...) that uses va_list/va_start/va_arg to sum its
//   variadic arguments by format character ('i' int, 'd' double cast to int,
//   'c' char from int), then calls it twice from main.
//   SafeC has no Clang blocks and no va_list/varargs lowering, a str has
//   no == or length and s[i] is u8, and `true`/`false` literals are
//   unlowered, so the block becomes a plain named fn addthem, the format
//   string becomes a fixed [16]i32 array of character codes plus a length,
//   the variadic arguments become three typed slots a/b/c with a count
//   saying how many `i`/`d` arguments to consume exactly as the two
//   upstream calls ("ii",10,20) and ("idc",30,40.0,'a') do, and the
//   *p switch becomes an if-chain on each code with break = arm end.
//   The C main shape (two calls, return 1 on mismatch, else 0) is kept.
//   The `c` vararg branch adds (c as i32); note 'a' is passed as its
//   integer code 97 via a typed i32 local in main (a char literal would
//   unify to char, whose casts emit an undefined helper).
fn addthem(fmt: [16]i32, flen: i32, a0: i32, a1: f64, a2: i32) -> c_long {
    var result: c_long = 0;
    var ai: i32 = 0;
    for (var k: i32 = 0; k < flen; k += 1) {
        var ch: i32 = fmt[k];
        if (ch == 105) {
            if (ai == 0) {
                var v0: i32 = a0;
                result += v0 as c_long;
            } else {
                result += a1 as i32 as c_long;
            }
            ai += 1;
        }
        if (ch == 100) {
            var dv: i32 = a1 as i32;
            result += dv as c_long;
            ai += 1;
        }
        if (ch == 99) {
            var cv: i32 = a2;
            result += cv as c_long;
            ai += 1;
        }
    }
    return result;
}

fn main() -> i32 {
    var fmt1: [16]i32 = [105, 105, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var fmt2: [16]i32 = [105, 100, 99, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var acode: i32 = 97;
    var testresult: c_long = addthem(fmt1, 2, 10, 20.0, 0);
    if (testresult != 30) {
        return 1;
    }
    testresult = addthem(fmt2, 3, 30, 40.0, acode);
    if (testresult != 70 + acode as c_long) {
        return 1;
    }
    return 0;
}
