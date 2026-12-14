// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3262.c
// tags: conformance c2y
// review: ok
// c-note: upstream itself tests nothing: "Therefore, nothing is tested
// in this file; it serves as a reminder..." (byte-wise copy of va_list
// is UB-ish; clang documents it, no diagnostic possible for memcpy/manual
// copy). The only code is `int main() {}`.
// SafeC `int main() {}` with no return does not lower as a buildable
// program shape here, so main is added in canonical form returning 0
// (the C fall-off-the-end value). No va_list/memcpy/manual byte copy is
// added, keeping upstream's "nothing tested" intent.
fn main() -> i32 {
    return 0;
}
