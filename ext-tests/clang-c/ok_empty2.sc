// source: refs/rust/src/llvm-project/clang/test/Sema/empty2.c
// tags: sema
// review: ok
// c-note: upstream warns that empty structs/unions and structs/unions with
// only anonymous bit-fields are a GNU extension in C. SafeC rejects truly
// empty aggregates at build time (empty struct emits a sizeless C struct),
// so each type gets one dummy i32 field: emp_1..emp_6 keep their empty or
// zero-width-bit-field shape as a single dummy member, and the named-bit-
// field structs nonamed_1..nonamed_4 (int : 4, unsigned int : 4, which have
// no named members either) likewise collapse to one dummy i32 field each
// (bit-fields have no SafeC form). No upstream warnings survive: an ok_
// file must check clean. Added main returning 0 (upstream is -fsyntax-only,
// no main, types only); it instantiates one value of the first four types.
struct emp_1 { dummy: i32 }
union emp_2 { dummy: i32 }
struct emp_3 { dummy: i32 }
union emp_4 { dummy: i32 }
struct emp_5 { dummy: i32 }
union emp_6 { dummy: i32 }
struct nonamed_1 { dummy: i32 }
union nonamed_2 { dummy: i32 }
struct nonamed_3 { dummy: i32 }
union nonamed_4 { dummy: i32 }

fn main() -> i32 { unsafe {
    var bad: i32 = 0;
    var a: emp_1 = emp_1 { dummy: 1 };
    if (a.dummy != 1) { bad += 1; }
    var b: emp_2 = emp_2 { dummy: 2 };
    if (b.dummy != 2) { bad += 1; }
    var c: emp_3 = emp_3 { dummy: 3 };
    if (c.dummy != 3) { bad += 1; }
    var d: emp_4 = emp_4 { dummy: 4 };
    if (d.dummy != 4) { bad += 1; }
    return bad;
} }
