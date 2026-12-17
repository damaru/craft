// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990628-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __builtin_memset becomes cinclude string.h memset and malloc
// c-note: comes from cinclude stdlib.h, all in unsafe with the struct
// c-note: assignments; the anonymous sqlca struct is named Sqlca; the
// c-note: function-local static fetch_count becomes a file-scope var;
// c-note: (++fetch_count > 1 ? ...) is sequenced; sizeof(int) is
// c-note: spelled sizeof(i32) and sizeof(struct data_record) is
// c-note: sizeof(data_record).
use libc = cinclude("stdlib.h");
use cs = cinclude("string.h");
struct Sqlca {
    sqlcode: c_long,
}
struct data_record {
    dummy: i32,
    a: [100]i32,
}
var sqlca: Sqlca = Sqlca { sqlcode: 0 };
var data_ptr: ptr data_record = null;
var data_tmp: data_record = data_record { dummy: 0, a: [0, ..] };
var fetch_count: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn num_records() -> i32 {
    return 1;
}
fn fetch() -> void {
    unsafe {
        cs.memset((&data_tmp) as ptr void, 0x55 as c_int, sizeof(data_record));
        fetch_count += 1;
        if (fetch_count > 1) {
            sqlca.sqlcode = 100 as c_long;
        } else {
            sqlca.sqlcode = 0 as c_long;
        }
    }
}
fn load_data() -> void {
    var p: ptr data_record = null;
    var num: i32 = num_records();
    unsafe {
        data_ptr = libc.malloc((num as usize) * sizeof(data_record)) as ptr data_record;
        cs.memset(data_ptr as ptr void, 0xaa as c_int, (num as usize) * sizeof(data_record));
    }
    fetch();
    unsafe {
        p = data_ptr;
    }
    while (true) {
        var code: c_long = 0;
        unsafe {
            code = sqlca.sqlcode;
        }
        if (code != (0 as c_long)) {
            break;
        }
        unsafe {
            *p = data_tmp;
            p = p + 1;
        }
        fetch();
    }
}
fn main() -> i32 {
    var dval: i32 = 0;
    load_data();
    unsafe {
        dval = (*data_ptr).dummy;
    }
    if (sizeof(i32) == (2 as usize) && dval != 0x5555) {
        abort();
    } else if (sizeof(i32) > (2 as usize) && dval != 0x55555555) {
        abort();
    }
    exit(0);
    return 0;
}
