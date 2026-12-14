// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3192.c
// tags: conformance c2y
// review: ok
// c-note: upstream is expected-no-diagnostics: _Static_assert(TEST_VAL(ch))
// for ch in A-F,a-f, !TEST_VAL for G,h, and GET_VAL(ch)==0xA..0xF for each
// hex digit (sequential hexdigits). SafeC has no _Static_assert and char
// literals are `char`, not i32/c_char: `'A'` cannot unify with i32 or
// c_char (E300) and `x as c_char` emits an undefined helper, so each char
// is spelled `'A' as i32` (typed by the cast) and TEST_VAL/GET_VAL become
// plain fns taking i32. Every _Static_assert becomes a runtime check in
// main (added; upstream C has none) counting failures in `bad` (0 expected).
// The ternary in GET_VAL becomes if/else; hex literals 0xA..0xF stay.
fn test_val(ch: i32) -> i32 {
    var hi: i32 = 'A' as i32;
    var hf: i32 = 'F' as i32;
    var lo: i32 = 'a' as i32;
    var lf: i32 = 'f' as i32;
    if (ch >= hi && ch <= hf) { return 1; }
    if (ch >= lo && ch <= lf) { return 1; }
    return 0;
}

fn get_val(ch: i32) -> i32 {
    var hi: i32 = 'A' as i32;
    var hf: i32 = 'F' as i32;
    if (ch >= hi && ch <= hf) {
        return (ch - hi) + 10;
    }
    var lo: i32 = 'a' as i32;
    return (ch - lo) + 10;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_val('A' as i32) == 0) { bad += 1; }
    if (test_val('B' as i32) == 0) { bad += 1; }
    if (test_val('C' as i32) == 0) { bad += 1; }
    if (test_val('D' as i32) == 0) { bad += 1; }
    if (test_val('E' as i32) == 0) { bad += 1; }
    if (test_val('F' as i32) == 0) { bad += 1; }
    if (test_val('a' as i32) == 0) { bad += 1; }
    if (test_val('b' as i32) == 0) { bad += 1; }
    if (test_val('c' as i32) == 0) { bad += 1; }
    if (test_val('d' as i32) == 0) { bad += 1; }
    if (test_val('e' as i32) == 0) { bad += 1; }
    if (test_val('f' as i32) == 0) { bad += 1; }
    if (test_val('G' as i32) != 0) { bad += 1; }
    if (test_val('h' as i32) != 0) { bad += 1; }
    if (get_val('A' as i32) != 0xA) { bad += 1; }
    if (get_val('B' as i32) != 0xB) { bad += 1; }
    if (get_val('C' as i32) != 0xC) { bad += 1; }
    if (get_val('D' as i32) != 0xD) { bad += 1; }
    if (get_val('E' as i32) != 0xE) { bad += 1; }
    if (get_val('F' as i32) != 0xF) { bad += 1; }
    if (get_val('a' as i32) != 0xA) { bad += 1; }
    if (get_val('b' as i32) != 0xB) { bad += 1; }
    if (get_val('c' as i32) != 0xC) { bad += 1; }
    if (get_val('d' as i32) != 0xD) { bad += 1; }
    if (get_val('e' as i32) != 0xE) { bad += 1; }
    if (get_val('f' as i32) != 0xF) { bad += 1; }
    return bad;
}
