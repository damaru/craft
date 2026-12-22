// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20090113-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline dropped. Forward declarations and the unused descriptor type
// c-note: dropped; definitions ordered so ptr fields reference later types.
// c-note: bits array length computed: (128+63)/64 = 2; word-size expressions
// c-note: folded to 128/64 (same values as the -3 variant). !bi->bits written as
// c-note: an == 0 test. All field access through ptr params is in unsafe via
// c-note: local pointer copies.
struct obstack { }
struct bitmap_obstack { elements: ptr bitmap_element_def, heads: ptr bitmap_head_def, obstack: obstack }
struct bitmap_element_def { next: ptr bitmap_element_def, prev: ptr bitmap_element_def, indx: c_uint, bits: [2]c_ulong }
struct bitmap_head_def { first: ptr bitmap_element_def, current: ptr bitmap_element_def, indx: c_uint, obstack: ptr bitmap_obstack }
type bitmap = ptr bitmap_head_def;
type const_bitmap = ptr bitmap_head_def;
struct bitmap_iterator { elt1: ptr bitmap_element_def, elt2: ptr bitmap_element_def, word_no: c_uint, bits: c_ulong }
var bitmap_zero_bits: bitmap_element_def = bitmap_element_def { next: null, prev: null, indx: 0 as c_uint, bits: [0 as c_ulong, 0 as c_ulong] };
extern "C" {
    fn abort() -> void;
}
fn bmp_iter_set_init(bi: ptr bitmap_iterator, map: const_bitmap, var start_bit: c_uint, bit_no: ptr c_uint) -> void {
    var bp: ptr bitmap_iterator = bi;
    var mp: const_bitmap = map;
    var bn: ptr c_uint = bit_no;
    unsafe {
        (*bp).elt1 = (*mp).first;
        (*bp).elt2 = null;
        while (true) {
            if ((*bp).elt1 == null) {
                (*bp).elt1 = (&bitmap_zero_bits) as ptr bitmap_element_def;
                break;
            }
            if ((*(*bp).elt1).indx >= start_bit / (128 as c_uint)) {
                break;
            }
            (*bp).elt1 = (*(*bp).elt1).next;
        }
        if ((*(*bp).elt1).indx != start_bit / (128 as c_uint)) {
            start_bit = (*(*bp).elt1).indx * (128 as c_uint);
        }
        (*bp).word_no = (start_bit / (64 as c_uint)) % (2 as c_uint);
        (*bp).bits = (*(*bp).elt1).bits[(*bp).word_no as usize];
        (*bp).bits = (*bp).bits >> (start_bit % (64 as c_uint));
        if ((*bp).bits == 0 as c_ulong) {
            start_bit += 1 as c_uint;
        }
        *bn = start_bit;
    }
    return;
}
fn bmp_iter_next(bi: ptr bitmap_iterator, bit_no: ptr c_uint) -> void {
    var bp: ptr bitmap_iterator = bi;
    var bn: ptr c_uint = bit_no;
    unsafe {
        (*bp).bits = (*bp).bits >> 1;
        *bn += 1 as c_uint;
    }
    return;
}
fn bmp_iter_set_tail(bi: ptr bitmap_iterator, bit_no: ptr c_uint) -> c_uchar {
    var bp: ptr bitmap_iterator = bi;
    var bn: ptr c_uint = bit_no;
    unsafe {
        while (((*bp).bits & (1 as c_ulong)) == 0 as c_ulong) {
            (*bp).bits = (*bp).bits >> 1;
            *bn += 1 as c_uint;
        }
        return 1 as c_uchar;
    }
}
fn bmp_iter_set(bi: ptr bitmap_iterator, bit_no: ptr c_uint) -> c_uchar {
    var bp: ptr bitmap_iterator = bi;
    var bn: ptr c_uint = bit_no;
    unsafe {
        var bno: c_uint = *bn;
        var bits: c_ulong = (*bp).bits;
        if (bits != 0 as c_ulong) {
            while ((bits & (1 as c_ulong)) == 0 as c_ulong) {
                bits = bits >> 1;
                bno += 1 as c_uint;
            }
            *bn = bno;
            return 1 as c_uchar;
        }
        *bn = ((bno + (63 as c_uint)) / (64 as c_uint)) * (64 as c_uint);
        (*bp).word_no += 1 as c_uint;
        var elt1: ptr bitmap_element_def = (*bp).elt1;
        while (true) {
            while ((*bp).word_no != 2 as c_uint) {
                (*bp).bits = (*elt1).bits[(*bp).word_no as usize];
                if ((*bp).bits != 0 as c_ulong) {
                    (*bp).elt1 = elt1;
                    return bmp_iter_set_tail(bi, bit_no);
                }
                *bn += 64 as c_uint;
                (*bp).word_no += 1 as c_uint;
            }
            elt1 = (*elt1).next;
            if (elt1 == null) {
                (*bp).elt1 = elt1;
                return 0 as c_uchar;
            }
            *bn = (*elt1).indx * (128 as c_uint);
            (*bp).word_no = 0 as c_uint;
        }
    }
}
fn catchme(i: i32) -> void {
    if (i != 0 && i != 64) {
        abort();
    }
    return;
}
fn foobar(chain: ptr bitmap_head_def) -> void {
    var rsi: bitmap_iterator = bitmap_iterator { elt1: null, elt2: null, word_no: 0 as c_uint, bits: 0 as c_ulong };
    var regno: c_uint = 0 as c_uint;
    bmp_iter_set_init((&rsi) as ptr bitmap_iterator, chain, 0 as c_uint, (&regno) as ptr c_uint);
    while (bmp_iter_set((&rsi) as ptr bitmap_iterator, (&regno) as ptr c_uint) != 0 as c_uchar) {
        catchme(regno as i32);
        bmp_iter_next((&rsi) as ptr bitmap_iterator, (&regno) as ptr c_uint);
    }
    return;
}
fn main() -> i32 {
    var elem: bitmap_element_def = bitmap_element_def { next: null, prev: null, indx: 0 as c_uint, bits: [1 as c_ulong, 1 as c_ulong] };
    var live_throughout: bitmap_head_def = bitmap_head_def { first: (&elem) as ptr bitmap_element_def, current: (&elem) as ptr bitmap_element_def, indx: 0 as c_uint, obstack: null };
    foobar((&live_throughout) as ptr bitmap_head_def);
    return 0;
}
