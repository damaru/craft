// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43417.c
// tags: portable c89 needs-libc
// c-note: extern optarg is defined here as a var global (no extern data
// c-note: declarations) and read inside unsafe. Uninitialised pid_cntr
// c-note: and i are zero-initialised. The getopt assignment in the loop
// c-note: condition is sequenced, the threshold 1024*1024*1024 is folded
// c-note: to 1073741824, and a return 0 is appended (C main falls off).
extern "C" {
    fn getopt(argc: c_int, argv: ptr ptr c_char, optstring: ptr const c_char) -> c_uint;
    fn atoll(s: ptr const c_char) -> c_ulonglong;
    fn fork() -> c_int;
    fn kill(pid: c_int, sig: c_int) -> c_int;
}
var optarg: ptr const c_char = null;
var pid_count: i32 = 0;
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var cval: c_uint = 0;
    var maxbytes: c_ulonglong = 0;
    var thresh: c_ulonglong = 1073741824;
    var i: i32 = 0;
    var pid_cntr: i32 = 0;
    var pid: i32 = 0;
    var pid_list: [1000]i32 = [0, ..];
    while (true) {
        cval = getopt(argc as c_int, argv, "c:b:p:wvh");
        if ((cval as i32) == -1) {
            break;
        }
        match ((cval as c_char) as i32) {
            98 => {
                var oa: ptr const c_char = null;
                unsafe {
                    oa = optarg;
                }
                maxbytes = atoll(oa);
            }
            default => { }
        }
    }
    pid = fork() as i32;
    while ((pid != 0) && (maxbytes > thresh)) {
        maxbytes = maxbytes - thresh;
        pid = fork() as i32;
        if (pid != 0) {
            pid_cntr += 1;
        }
        pid_list[i as usize] = pid;
    }
    while (true) {
        var pc: i32 = 0;
        unsafe {
            pc = pid_count;
        }
        if (pc >= pid_cntr) {
            break;
        }
    }
    kill(pid_list[i as usize] as c_int, 9);
    return 0;
}
