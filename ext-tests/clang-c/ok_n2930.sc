// source: refs/rust/src/llvm-project/clang/test/C/C23/n2930.c
// tags: c23
// review: fixed remove_quals is only read, so it became an item const (E401)
// c-note: upstream is -verify for WG14 N2930 (renaming remove_quals): the
// only error is `int typeof_unqual;` (a variable named like the
// typeof_unqual keyword, then `typeof_unqual(remove_quals) val;` is parsed
// as a declaration). SafeC has no typeof_unqual keyword to collide with, so
// as an ok_ file the well-formed shape is kept: remove_quals is a plain i32
// global and `typeof_unqual(remove_quals) val` becomes a plain i32 val
// initialised from remove_quals (the expected-error arm cannot be kept
// ill-formed in an ok_ file). main is added (C test has none) and checks
// val mirrors remove_quals.
const remove_quals: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    var val: i32 = remove_quals;
    if (val != 0) { bad += 1; }
    if (remove_quals != 0) { bad += 1; }
    return bad;
}
