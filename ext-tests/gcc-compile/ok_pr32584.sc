// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32584.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: the #define unsigned (empty) / #undef unsigned kludge
// c-note: has no effect on the two __SIZE_TYPE__ typedefs between
// c-note: it and is dropped. __SIZE_TYPE__ is usize and __ssize_t
// c-note: is isize. The anonymous enum is named gconv_error. The
// c-note: pointer typedefs *BBOXPTR etc become ptr type aliases.
// c-note: __gconv_step is only used through pointers; defined as
// c-note: an empty struct. numcells/numterms are defined var
// c-note: globals (TI-43), re-read inside unsafe. The variable
// c-note: named ptr is renamed ptr_ (ptr is a type keyword).
type size_t = usize;
type __ssize_t = isize;
struct __mbstate_t {
}
struct _G_fpos64_t {
}
enum gconv_error { __GCONV_INTERNAL_ERROR }
struct __gconv_step {
}
type __gconv_trans_fct = (ptr __gconv_step, ptr usize) -> i32;
type __gconv_trans_context_fct = (ptr void, ptr const c_uchar, ptr c_uchar, usize) -> i32;
struct __gconv_trans_data {
}
struct _IO_marker {
}
type __io_write_fn = (ptr void, ptr const c_char, usize) -> isize;
struct blockbox {
}
type BBOXPTR = ptr blockbox;
type BBOX = blockbox;
struct netbox {
}
type NBOXPTR = ptr netbox;
type NBOX = netbox;
struct termbox {
    nextterm: ptr termbox
}
type TEBOXPTR = ptr termbox;
type TEBOX = termbox;
struct tilebox {
    termsptr: TEBOXPTR
}
type TIBOXPTR = ptr tilebox;
type TIBOX = tilebox;
struct cellbox {
    tileptr: TIBOXPTR
}
type CBOXPTR = ptr cellbox;
type CBOX = cellbox;
struct dimbox {
}
type DBOX = dimbox;
struct rowbox {
}
type ROWBOX = rowbox;
struct binbox {
}
type CHANGRDBOX = binbox;
var numcells: i32 = 0;
var numterms: i32 = 0;
fn sortpin() -> void {
    var j: i32 = 0;
    var n: i32 = 0;
    var cell: i32 = 0;
    var ptr_: CBOXPTR = null;
    var tile: TIBOXPTR = null;
    var term: TEBOXPTR = null;
    var xpptr: ptr TEBOXPTR = null;
    cell = 1;
    while (true) {
        var bound: i32 = 0;
        unsafe {
            bound = numcells + numterms;
        }
        if (!(cell <= bound)) {
            break;
        }
        unsafe {
            tile = (*ptr_).tileptr;
        }
        if (tile == null) {
        }
        n = 0;
        unsafe {
            term = (*tile).termsptr;
        }
        while (term != null) {
            n += 1;
            unsafe {
                xpptr[n as usize] = term;
                term = (*term).nextterm;
            }
        }
        unsafe {
            xpptr[(n + 1) as usize] = null;
            var tp: TIBOXPTR = (*ptr_).tileptr;
            (*tp).termsptr = xpptr[1];
        }
        j = 1;
        while (j <= n) {
            j += 1;
        }
        cell += 1;
    }
}
