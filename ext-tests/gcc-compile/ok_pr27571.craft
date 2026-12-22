// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr27571.c
// tags: portable c89
// c-note: the switch fall-through from case 0 into case 1 (and
// c-note: from case 1 into the decimalvalue group) is spelled by
// c-note: repeating the tails in each match arm. *count/*storage
// c-note: reads are inside unsafe; the while condition is re-read
// c-note: at the head of each iteration as a break test.
extern "C" {
    fn r3isseparator(cc: i32) -> i32;
    fn r3isdigit(cc: i32) -> void;
    fn r3decimalvalue(cc: i32) -> void;
}
fn r7todouble(storage: ptr i32, count: ptr i32) -> void {
    var i: i32 = 0;
    var state: i32 = 0;
    var cc: i32 = 0;
    while (true) {
        var cnt: i32 = 0;
        unsafe {
            cnt = *count;
        }
        if (!(i > cnt)) {
            break;
        }
        unsafe {
            cc = *storage;
        }
        match (state) {
            0 => {
                if (r3isseparator(cc) != 0) {
                    state = 1;
                }
                r3isdigit(cc);
                r3decimalvalue(cc);
            }
            1 => {
                r3isdigit(cc);
                r3decimalvalue(cc);
            }
            2 | 5 | 6 => {
                r3decimalvalue(cc);
            }
            default => {
            }
        }
        i += 1;
    }
}
