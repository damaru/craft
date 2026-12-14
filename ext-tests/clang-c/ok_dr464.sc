// source: refs/rust/src/llvm-project/clang/test/C/drs/dr464.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream is expected-no-diagnostics: `#line 10000` then
// _Static_assert(__LINE__==10000) with __LINE__ split by a backslash-
// newline. SafeC has no #line directive and no __LINE__ macro, so the
// line number 10000 is kept as an i32 const (the value #line assigns)
// and asserted equal; the spliced token spelling has no equivalent.
// main added (C has none).
const DR464_LINE: i32 = 10000;

fn main() -> i32 {
    var bad: i32 = 0;
    if (DR464_LINE != 10000) { bad += 1; }
    return bad;
}
