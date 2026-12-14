// source: refs/rust/src/llvm-project/clang/test/Parser/ms-empty-enum.c
// tags: parser ms-extensions
// review: fixed read-only alias globals a_val/b_val/c_val became const (E401)
// c-note: upstream warns that empty enumeration types (and a fixed
// underlying type) are Microsoft extensions: `typedef enum tag1 { } A`,
// the tag2 twin, and `typedef enum : unsigned { } C`. SafeC enums
// cannot be empty and have no fixed-underlying-type spelling, so each
// typedef becomes an i32-typed alias keeping the C typedef name as a
// type alias (type A = i32), the fixed-underlying C case noting
// unsigned in the c-note, and the MS warnings disappear with the
// well-formed shape. main is added for run mode (the C test has none)
// asserting a variable of each alias type defaults to 0.
type A = i32;
type B = i32;
type C = c_uint;

const a_val: A = 0;
const b_val: B = 0;
const c_val: C = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if (a_val != 0) { bad += 1; }
    if (b_val != 0) { bad += 1; }
    if (c_val != 0) { bad += 1; }
    return bad;
}
