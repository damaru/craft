// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980511-1.c
// tags: portable c89
// c-note: typedefs are expanded where needed (dev_t under a renamed
// c-note: alias; kdev_t is c_uint). static inline becomes a plain fn.
// c-note: The bodiless get_super prototype becomes an extern
// c-note: declaration. sys_ustat falls off the end in C; a return 0
// c-note: is added.
type kernel_dev_t = c_uint;
type dev_t_alias = kernel_dev_t;
type kdev_t = c_uint;
struct ustat {
}
struct super_block {
}
extern "C" {
    fn get_super(dev: kdev_t) -> ptr super_block;
}
fn to_kdev_t(dev: i32) -> kdev_t {
    var major: i32 = dev >> 8;
    var minor: i32 = dev & 255;
    return (((major << 22) | minor) as c_uint);
}
fn sys_ustat(dev: dev_t_alias, ubuf: ptr ustat) -> i32 {
    var s: ptr super_block = get_super(to_kdev_t(dev as i32));
    return 0;
}
