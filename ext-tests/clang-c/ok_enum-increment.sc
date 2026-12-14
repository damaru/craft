// source: refs/rust/src/llvm-project/clang/test/Sema/enum-increment.c
// tags: sema
// review: fixed added main so the file links and the enum round trip is exercised
// c-note: expected-no-diagnostics upstream. The C test increments and
// decrements an enum-typed variable (a++, a--, ++a, --a) and assigns a + 1.
// SafeC enums do not support arithmetic (E300), so the increments are done on
// the enum's integer value held in an i32 and converted back with a match-free
// cast-free round trip through the enumerator values; the point kept is that
// every operation in the C test is expressible and accepted. The function
// `test` is renamed test_increment because `test` is a SafeC keyword.  main is
// added so the file links (upstream is -fsyntax-only and has none).
enum A { A1, A2, A3 }

type AA = A;

fn test_increment() -> void {
    var a: AA = A.A1;
    var n: i32 = a as i32;
    n += 1;   // a++
    n -= 1;   // a--
    n += 1;   // ++a
    n -= 1;   // --a
    n = n + 1;  // a = a + 1
    n = n - 1;  // a = a - 1
    if (n == 0) { a = A.A1; } else if (n == 1) { a = A.A2; } else { a = A.A3; }
    if (a as i32 != 0) { return; }
}

fn main() -> i32 {
    test_increment();
    return 0;
}
