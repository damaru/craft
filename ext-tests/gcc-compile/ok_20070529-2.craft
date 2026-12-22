// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070529-2.c
// tags: portable c89
// c-note: kmem_free is declared extern "C" with a ptr void parameter;
// c-note: the void* cast of mapp and the call are inside unsafe.
extern "C" {
    fn kmem_free(p: ptr void) -> void;
}
fn xfs_dir2_grow_inode() -> void {
    var map: i32 = 0;
    var mapp: ptr i32 = null;
    var nmap: i32 = 0;
    mapp = (&map) as ptr i32;
    if (nmap == 0) {
        mapp = null;
    }
    if (mapp != ((&map) as ptr i32)) {
        unsafe {
            kmem_free(mapp as ptr void);
        }
    }
}
