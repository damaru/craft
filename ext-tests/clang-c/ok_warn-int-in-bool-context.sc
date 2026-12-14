// source: refs/rust/src/llvm-project/clang/test/Sema/warn-int-in-bool-context.c
// tags: sema
// review: ok
// c-note: upstream is -verify for -Wint-in-bool-context: converting a shift
// result (or an enum constant) to boolean warns. SafeC has no warning
// surface here, so the _Bool conversions are kept as i32 0/1 assignments
// (bool locals do lower since 9e6464c, but the alias keeps the C shapes);
// the macro case stays a plain
// call-shaped shift. `test` is reserved in SafeC so the C test() becomes test_fn(). main is added for the run-mode area.
type boolean = i32;

enum num { zero, one, two }

fn test_fn(a0: i32, b: c_uint, n: num) -> i32 {
    var a: i32 = a0;
    var r: boolean = 0;
    r = a << a;
    r = a << a;
    r = 1 << 7;
    r = 2 << 2;
    r = 0 << a;
    r = 0 << 2;
    r = 1 << 0;
    r = 1 << 2;
    r = 2 << (b as i32);
    r = (2 << (b as i32)) as c_uint as i32;
    r = (b as i32) << 7;
    r = 1 << a;
    r = 2 << a;
    r = a << 7;
    r = 1 << a;
    if ((2 << a) != 0) {
        return a;
    }
    a = if ((1 << 2) != 0) { 0 } else { 1 };
    a = if ((1 << a) != 0) { 0 } else { 1 };
    var i: i32 = 0;
    for (i = 0; (1 << a) != 0; i += 1) {
        if (i >= 1) {
            break;
        }
    }
    if ((a << 2) != 0) {
        return a;
    }
    if (n as i32 != 0) {
        return a;
    }
    if ((n as i32) == 1) {
        return a;
    }
    if (r != 0) {
        return a;
    }
    if ((1 << 5) != 0) {
        return a;
    }
    return 1 << a;
}

fn GH64356(arg: i32) -> i32 {
    if (arg == 1) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var r: i32 = test_fn(1, 1, num.two) + GH64356(1);
    return r & 0;
}
