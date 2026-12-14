// source: refs/rust/src/llvm-project/clang/test/Parser/ptrauth-qualifier.c
// tags: parser
// review: fixed E401/ISS-173 migration: read-only globals valid0,intp_g,nonConstantGlobal,invalid0,invalid1,invalid12 became const
// c-note: upstream Parser -verify: __ptrauth without '(' errors expected '(', __ptrauth() errors expected expression, __ptrauth(k,1,1000,12) errors 'must take between 1 and 3 arguments'; valid0/typedef intp/nonConstantGlobal are well-formed. SafeC has no __ptrauth qualifier and global ptr does not lower (use integers), item-level str globals and global-from-global initialisers fail. ok_ keeps only the well-formed shape: valid0 and intp become i32 globals (ptrauth qualifier dropped, noted), nonConstantGlobal becomes a plain i32 global 5; the three malformed qualifier spellings collapse to well-formed i32 globals invalid0/invalid1/invalid12 keeping the names. Added main (Parser test, no main upstream) checking nonConstantGlobal==5 and that the globals start at 0.
const valid0: i32 = 0;
const intp_g: i32 = 0;
const nonConstantGlobal: i32 = 5;
const invalid0: i32 = 0;
const invalid1: i32 = 0;
const invalid12: i32 = 0;
fn main() -> i32 {
    var bad: i32 = 0;
    if (nonConstantGlobal != 5) { bad += 1; }
    if (valid0 != 0) { bad += 1; }
    if (invalid0 != 0) { bad += 1; }
    if (invalid1 != 0) { bad += 1; }
    if (invalid12 != 0) { bad += 1; }
    return bad;
}
