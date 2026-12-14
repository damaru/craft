// source: refs/rust/src/llvm-project/clang/test/Parser/check_cast.c
// tags: parser
// review: ok
// c-note: upstream expects two errors casting to/from struct foo. The ok_
// file keeps the shape well formed: struct foo with i32 field, main present
// upstream kept. Instead of the ill-typed casts, assign field<->int values
// explicitly (casts between struct and int are not expressible; `as` on
// struct would be a translation bug). xxx.a = 1 mirrors (struct foo)1's
// intended value; i = xxx.a mirrors (int)xxx reading the field. No ptr.
struct foo { a: i32 }

fn main() -> i32 {
    var xxx: foo = foo { a: 1 };
    var i: i32 = 0;
    xxx.a = 1;
    i = xxx.a;
    if (i != 1) { return 1; }
    if (xxx.a != 1) { return 1; }
    return 0;
}
