// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010520-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const expr_hash_table_size: c_uint = 1 as c_uint;

fn main() -> i32 {
    var del: i32 = 1;
    var i: c_uint = 0 as c_uint;
    if i < expr_hash_table_size && del != 0 {
        exit(0);
    }
    abort();
    return 0;
}
