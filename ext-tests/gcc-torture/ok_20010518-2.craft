// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010518-2.c
// tags: portable c89 needs-libc
// c-note: packed attributes are dropped (the test only stores and loads
// c-note: fields, not layout); volatile is dropped; anonymous structs are
// c-note: named BStruct and AStruct; the compound literal becomes a struct
// c-note: literal with the trailing e struct zero-initialized.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct BStruct { b0: c_char, b1: c_char, b2: c_char, b3: c_char, b4: c_char, b5: c_char }
struct AStruct { a: c_short, b: c_long, c: c_short, d: c_short, e: BStruct }

fn main() -> i32 {
    var b: AStruct = AStruct {
        a: 0 as c_short, b: 0 as c_long, c: 0 as c_short, d: 0 as c_short,
        e: BStruct { b0: 0 as c_char, b1: 0 as c_char, b2: 0 as c_char, b3: 0 as c_char, b4: 0 as c_char, b5: 0 as c_char }
    };
    var pa: ptr AStruct = (&b) as ptr AStruct;
    unsafe {
        *pa = AStruct {
            a: 1 as c_short, b: 2 as c_long, c: 3 as c_short, d: 4 as c_short,
            e: BStruct { b0: 0 as c_char, b1: 0 as c_char, b2: 0 as c_char, b3: 0 as c_char, b4: 0 as c_char, b5: 0 as c_char }
        };
        (*pa).e.b4 = 'c' as c_char;
        if (*pa).a != (1 as c_short) || (*pa).b != (2 as c_long) || (*pa).c != (3 as c_short) || (*pa).d != (4 as c_short) || (*pa).e.b4 != ('c' as c_char) {
            abort();
        }
    }
    exit(0);
    return 0;
}
