// mode: run
// exit: 2
// q: Q94 Q136 Q200
// A plain enum with an underlying type and explicit discriminants compares
// the same way: equal discriminants iff the same variant (Q200, generics.md
// §4: the builtin PartialEq/Eq answer is unchanged by discriminants).
enum Code: u8 { Ok = 0, Fail = 2, Other = 7 }

fn main() -> i32 {
    const a = Code.Ok;
    const b = Code.Fail;
    if a == b {
        return 1;
    }
    if a != b {
        return 2;
    }
    return 0;
}
