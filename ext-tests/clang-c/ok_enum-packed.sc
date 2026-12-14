// source: refs/rust/src/llvm-project/clang/test/Sema/enum-packed.c
// tags: sema
// review: fixed added main calling test_E for every enumerator so all match arms run
// c-note: expected-no-diagnostics upstream (PR7477: a switch over a packed
// enum must not crash). SafeC has no attributes and its enums have a natural
// layout, so the `packed` attribute is dropped; the switch becomes a `match`
// with one arm per enumerator.  main is added so the file links (upstream is
// -fsyntax-only and has none).
enum E {
    Ea, Eb, Ec, Ed,
}

fn test_E(e: E) -> void {
    match (e) {
        E.Ea => { }
        E.Eb => { }
        E.Ec => { }
        E.Ed => { }
    }
}

fn main() -> i32 {
    test_E(E.Ea);
    test_E(E.Eb);
    test_E(E.Ec);
    test_E(E.Ed);
    return 0;
}
