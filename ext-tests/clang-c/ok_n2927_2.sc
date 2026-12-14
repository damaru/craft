// source: refs/rust/src/llvm-project/clang/test/C/C23/n2927_2.c
// tags: c23
// review: ok
// c-note: upstream is a -emit-llvm FileCheck test (C2x 6.7.2.5 Example 5):
// vla_size(n) returns sizeof(typeof_unqual(char[n+3])), i.e. n+3, and
// main returns (int)vla_size(10) == 13. SafeC has no VLA types and sizeof(T)
// is E600-slice (needs a compile-time extent), so the execution-time sizeof
// is written as the equivalent arithmetic (n as c_ulonglong) + 3 via a typed
// c_ulonglong local/literal (literal casts like `0 as c_ulonglong` are E314,
// and mixed int arithmetic is E300 so the cast is explicit). Keeping the
// upstream main, which returns 13, would exit non-zero, so as an ok_ file
// main checks vla_size(10)==13 through a bad-count and returns 0; the
// (int) cast of the result is `as i32` on the typed local. No main was
// missing upstream, but its return value is restructured this way and noted
// here (ok_ files must exit 0).
fn vla_size(n: i32) -> c_ulonglong {
    var three: c_ulonglong = 3;
    var t: c_ulonglong = n as c_ulonglong;
    t = t + three;
    return t;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var r: c_ulonglong = vla_size(10);
    var ri: i32 = r as i32;
    if (ri != 13) { bad += 1; }
    return bad;
}
