// source: refs/rust/src/llvm-project/clang/test/Sema/gcc_ms_struct.c
// tags: sema
// review: ok
// c-note: upstream is -verify: gcc_struct+ms_struct on one struct is an
// error in either order (t1,t2,t4; pragma-off t4), while an attribute
// unambiguously overriding #pragma ms_struct on is clean (t3). SafeC has
// no ms_struct/gcc_struct attributes or pragma, so the four anonymous
// structs become named structs with an i32 field each and the conflicting
// attribute pairs are normalised to the single surviving attribute (t3
// keeps gcc_struct, t1/t2/t4 keep the second-listed form); instances are
// integer handles holding the char count of the attribute kept. main
// added (upstream has none), returns 0.
struct T1 { a: i32 }
struct T2 { a: i32 }
struct T3 { a: i32 }
struct T4 { a: i32 }

fn main() -> i32 {
    var t1: T1 = T1 { a: 7 };
    var t2: T2 = T2 { a: 7 };
    var t3: T3 = T3 { a: 10 };
    var t4: T4 = T4 { a: 10 };
    var x: i32 = t1.a + t2.a + t3.a + t4.a;
    if (x == 99) { x += 1; }
    return 0;
}
