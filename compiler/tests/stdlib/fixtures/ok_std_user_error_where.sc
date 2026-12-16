// q: Q93
// p14: the user error type used through a `where Error(T)` function that
// calls `e.message()`.  Checked here; the build is blocked on generic
// function lowering (no monomorphiser yet, ISS-701) so the script runs
// `safec check` on this fixture only.
use error = include(std/error.sc);
use c = cinclude("string.h");

enum MyErr { Empty, TooLong(usize) }

fn MyErr.message(a: lifetime, self: ref(a, MyErr)) -> str(a) {
    return match *self {
        MyErr.Empty => { "empty input" }
        MyErr.TooLong(_) => { "input too long" }
    };
}

satisfy error.Error(MyErr) { const message = MyErr.message; }

fn describe(T: type, e: ref(T)) -> str where error.Error(T) {
    return e.message();
}

fn main() -> i32 {
    const e: MyErr = MyErr.Empty;
    const s: str = describe(MyErr, &e);
    if unsafe { c.strcmp(s, "empty input") } != 0 { return 1; }
    return 0;
}
