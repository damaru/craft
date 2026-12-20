// Repro: std/os's `Signals.take` method cannot be called because the prelude
// builtin `take` wins method resolution: E300: builtin 'take' expects an
// exclusive borrow of an Option. Workaround: Signals.pending().
use os = include(std/os.sc);
fn main() -> i32 {
    const set = os.SignalSet.empty().with(os.Signal.Terminate);
    var sig = os.Signals.watch(set) or else (e) { return 1; };
    match sig.take() {
        Some(_) => { return 2; }
        None => { }
    }
    return 0;
}
