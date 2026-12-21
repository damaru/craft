// q: Q128 Q93
// A stdlib method named like a prelude builtin (`Signals.take`) resolves to
// the declared method, while the prelude builtin `take` still works on Option.
use os = include(std/os.sc);

fn prelude_take() -> Option(u8) {
    var o: Option(u8) = Some(7);
    return take(^o);
}

fn main() -> i32 {
    const set = os.SignalSet.empty().with(os.Signal.Terminate);
    var sig = os.Signals.watch(set) or else (e) { return 1; };
    match sig.take() {
        Some(_) => { return 2; }
        None => { }
    }
    match prelude_take() {
        Some(7) => { return 0; }
        _ => { return 3; }
    }
}
