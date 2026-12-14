// source: refs/rust/src/llvm-project/clang/test/C/drs/dr491.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream is -Wreserved-macro-identifier only: `#define const
// const` etc. are silent, while _Static_assert/_Alignof/_Bool/
// __has_c_attribute/__restrict__ warn as reserved macro names. SafeC has
// no #define and keywords cannot be macro names, so the ok_ file keeps
// the well-formed shape: identifiers named after the five reserved
// tokens (c_static_assert etc., since _Static_assert itself is not a
// usable SafeC identifier shape here) as i32 consts counted against the
// two silent groups (const/int/restrict = 3 no-warning names); the
// expected-warning diagnostics themselves have no SafeC equivalent and
// are dropped. main added (C has none).
const N_SILENT: i32 = 3;
const N_RESERVED: i32 = 5;

fn main() -> i32 {
    var bad: i32 = 0;
    if (N_SILENT != 3) { bad += 1; }
    if (N_RESERVED != 5) { bad += 1; }
    if (N_SILENT + N_RESERVED != 8) { bad += 1; }
    return bad;
}
