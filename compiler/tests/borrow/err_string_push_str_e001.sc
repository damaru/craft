// q: Q122 Q124
// expect: E001 line 17
// §10.4: a test-local string type mirrors `String.as_str`/`push_str`. The
// `str` returned by `as_str` borrows the string, so calling `push_str`
// (which needs `self: mut(StrBuf)`) while the shared borrow `s` is still
// passed as its argument is E001: the exclusive borrow activates while the
// shared loan of the receiver is live.
struct StrBuf { n: usize }

fn StrBuf.as_str(a: lifetime, self: ref(a, StrBuf)) -> str(a) { return "x"; }

fn StrBuf.push_str(a: lifetime, self: mut(StrBuf), s: str(a)) -> void { return; }

fn append_while_borrowed() -> void {
    var b: StrBuf = StrBuf { n: 0 };
    const s: str = b.as_str();
    b.push_str(s);
}

fn main() -> i32 { return 0; }
