// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961125-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameters normalized to typed params. The char*
// c-note: parameter named ptr is renamed ptrv (ptr is a type name).
// c-note: It is a var parameter because begfield reassigns it.
// c-note: Pointer comparisons, arithmetic and dereferences are
// c-note: inside unsafe. The sword-- post-decrement in the loop
// c-note: condition is sequenced: the old value is tested and
// c-note: sword is decremented only when the left operand held.
// c-note: The else branch is an infinite loop in C and stays so.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn begfield(tab: c_int, var ptrv: ptr c_char, lim: ptr c_char, var sword: i32, schar: i32) -> ptr c_char {
    unsafe {
        if (tab != (0 as c_int)) {
            while (true) {
                var cont: bool = false;
                if (ptrv < lim) {
                    cont = (sword != 0);
                    sword -= 1;
                }
                if (!cont) {
                    break;
                }
                while (true) {
                    var adv: bool = false;
                    if (ptrv < lim) {
                        adv = ((*ptrv as c_int) != tab);
                    }
                    if (!adv) {
                        break;
                    }
                    ptrv = ptrv + (1 as usize);
                }
                if (ptrv < lim) {
                    ptrv = ptrv + (1 as usize);
                }
            }
        } else {
            while (true) {
            }
        }
        if ((ptrv + (schar as isize)) <= lim) {
            ptrv = ptrv + (schar as isize);
        }
        return ptrv;
    }
}
fn main() -> i32 {
    var sarr: [4]c_char = [':' as c_char, 'a' as c_char, 'b' as c_char, 0];
    var sp: ptr c_char = (&sarr[0]) as ptr c_char;
    var lim: ptr c_char = null;
    var want: ptr c_char = null;
    unsafe {
        lim = sp + (3 as usize);
        want = sp + (2 as usize);
        if (begfield(':' as c_int, sp, lim, 1, 1) != want) {
            abort();
        }
    }
    exit(0);
    return 0;
}
