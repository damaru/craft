// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080929-1.c
// tags: portable c99
// c-note: the anonymous enum is named ubi_vol_e and its members are
// c-note: qualified. libubi_t is spelled ptr void. The struct named
// c-note: args would collide with the variable args, so the struct is
// c-note: renamed args_s. The static args initializer keeps its
// c-note: designated values. libubi_open/ubi_get_dev_info are
// c-note: declared extern "C". args reads/writes (var global) are
// c-note: sequenced inside unsafe through locals. main keeps its
// c-note: argc/argv parameters as written.
enum ubi_vol_e {
    UBI_DYNAMIC_VOLUME = 3,
    UBI_STATIC_VOLUME = 4
}
struct option {
    name: ptr const c_char,
    has_arg: i32,
    flag: ptr i32,
    val: i32
}
struct ubi_dev_info {
    leb_size: i32
}
struct args_s {
    vol_id: i32,
    vol_type: ubi_vol_e,
    bytes: c_longlong,
    lebs: i32,
    alignment: i32,
    node: ptr const c_char,
    maxavs: i32,
    devn: i32
}
var args: args_s = args_s { vol_id: -1, vol_type: ubi_vol_e.UBI_DYNAMIC_VOLUME, bytes: -1, lebs: -1, alignment: 1, node: null, maxavs: 0, devn: -1 };
extern "C" {
    fn libubi_open(x: i32) -> ptr void;
    fn ubi_get_dev_info(h: ptr void, s: ptr const c_char, info: ptr ubi_dev_info) -> i32;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var err: i32 = 0;
    var libubi: ptr void = null;
    var dev_info: ubi_dev_info = ubi_dev_info { leb_size: 0 };
    var node: ptr const c_char = null;
    var maxavs: i32 = 0;
    unsafe {
        node = args.node;
        maxavs = args.maxavs;
    }
    libubi = libubi_open(1);
    if (libubi == null) {
        return 0;
    }
    err = ubi_get_dev_info(libubi, node, (&dev_info) as ptr ubi_dev_info);
    if (maxavs != 0) {
        unsafe {
            args.bytes = dev_info.leb_size as c_longlong;
        }
    }
    return 0;
}
