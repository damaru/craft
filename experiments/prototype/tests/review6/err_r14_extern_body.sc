// expect: has no body
// R6-14 (spec 13.3): a function in an extern block is a declaration with ;
extern {
    fn f() -> i32 {
        return 1;
    }
}

fn main() -> void {
}
