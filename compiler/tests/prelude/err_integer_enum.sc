// expect: E505 line 13
// q: Q179
// An enum is not an integer type, even with an underlying type: Integer(E)
// has no satisfaction.
enum Code: u8 { A, B }

fn same(T: type, x: T) -> T where Integer(T) {
    return x;
}

fn main() -> i32 {
    const c = Code.A;
    const r: Code = same(Code, c);
    return 0;
}
