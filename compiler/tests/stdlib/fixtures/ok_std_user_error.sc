// q: Q93 Q128
// p14: a user error type satisfies error.Error and its message is called
// through the binding; the body is a match in value position (p12).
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

fn main() -> i32 {
    const e: MyErr = MyErr.Empty;
    const t: MyErr = MyErr.TooLong(12);
    if unsafe { c.strcmp(e.message(), "empty input") } != 0 { return 1; }
    if unsafe { c.strcmp(t.message(), "input too long") } != 0 { return 2; }
    return 0;
}
