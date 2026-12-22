// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031031-1.c
// tags: portable c89
// c-note: switch becomes match; the break statements become the
// c-note: ends of the match arms.
fn internal_insn_latency(insn_code: i32, insn2_code: i32) -> i32 {
    match (insn_code) {
        256 => {
            match (insn2_code) {
                267 | 266 | 265 | 264 | 263 => { return 8; }
                default => { }
            }
        }
        273 => {
            match (insn2_code) {
                267 | 266 => { return 5; }
                277 => { return 3; }
                default => { }
            }
        }
        default => { }
    }
    return 0;
}
