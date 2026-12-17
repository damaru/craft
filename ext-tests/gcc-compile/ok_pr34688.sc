// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34688.c
// tags: portable c89 needs-cpp
// c-note: the dg-skip-if line is dropped. Pointers to later types are
// c-note: used instead of forward declarations. The label field of
// c-note: php_stream_filter_ops is spelled str (not ptr const c_char) so
// c-note: the "convert.*" initializer is a plain literal. Uninitialised
// c-note: locals (scan_stat, icnt, ocnt, ps, pd, lb_ptr, lb_cnt) are
// c-note: spelled 0/null. The fall-through switch on scan_stat plus
// c-note: goto out in php_conv_qprint_decode_convert is flattened with
// c-note: entered/to_out/skip_rest flags: case 0 falls into case 1, and
// c-note: cases 1-2 fall through to cases 3-4 unless a case-1 break or
// c-note: the goto fired. Missing returns become 0/null/SUCCESS. The
// c-note: standard_filters pointers cannot be item initializers, so they
// c-note: are set inside unsafe at zm_startup entry.
struct hashtable_s { }
type HashTable = hashtable_s;
struct zvalue_value_s { ht: ptr HashTable }
struct _zval_struct { value: zvalue_value_s }
type zval = _zval_struct;
var php_output_globals: _zval_struct = _zval_struct { value: zvalue_value_s { ht: null } };
struct php_stream_s { }
type php_stream = php_stream_s;
struct php_stream_bucket_brigade_s { }
type php_stream_bucket_brigade = php_stream_bucket_brigade_s;
enum php_stream_filter_status { PSFS_ERR_FATAL, PSFS_FEED_ME, PSFS_PASS_ON }
type php_stream_filter_status_t = php_stream_filter_status;
struct _php_stream_filter { }
type php_stream_filter = _php_stream_filter;
struct php_stream_filter_ops_s { filter: (ptr php_stream, ptr php_stream_filter, ptr php_stream_bucket_brigade, ptr usize, i32) -> php_stream_filter_status_t, dtor: (ptr php_stream_filter) -> void, label: str }
type php_stream_filter_ops = php_stream_filter_ops_s;
struct php_stream_filter_factory_s { create_filter: (ptr const c_char, ptr _zval_struct, i32) -> ptr php_stream_filter }
type php_stream_filter_factory = php_stream_filter_factory_s;
enum php_conv_err { PHP_CONV_ERR_SUCCESS = 0, PHP_CONV_ERR_UNKNOWN, PHP_CONV_ERR_TOO_BIG, PHP_CONV_ERR_INVALID_SEQ, PHP_CONV_ERR_UNEXPECTED_EOS, PHP_CONV_ERR_EXISTS, PHP_CONV_ERR_MORE, PHP_CONV_ERR_ALLOC, PHP_CONV_ERR_NOT_FOUND }
type php_conv_err_t = php_conv_err;
struct php_conv_s { convert_op: (ptr php_conv_qprint_decode_s, ptr ptr const c_char, ptr usize, ptr ptr c_char, ptr usize) -> php_conv_err_t }
type php_conv = php_conv_s;
var php_conv_base64_decode: php_conv_s = php_conv_s { convert_op: null };
struct php_conv_qprint_decode_s { _super: php_conv_s, lbchars: ptr const c_char }
type php_conv_qprint_decode = php_conv_qprint_decode_s;
fn php_conv_qprint_decode_convert(inst: ptr php_conv_qprint_decode, in_pp: ptr ptr const c_char, in_left_p: ptr usize, out_pp: ptr ptr c_char, out_left_p: ptr usize) -> php_conv_err_t {
    var icnt: usize = 0;
    var ocnt: usize = 0;
    var ps: ptr c_char = null;
    var pd: ptr c_char = null;
    var scan_stat: i32 = 0;
    var lb_ptr: i32 = 0;
    var lb_cnt: usize = 0;
    var looping: bool = true;
    while (looping) {
        var to_out: bool = false;
        var skip_rest: bool = false;
        var entered0: bool = (scan_stat == 0);
        var entered1: bool = (scan_stat == 1);
        var entered2: bool = (scan_stat == 2);
        if (entered0) {
            var ch0: c_char = 0;
            unsafe {
                ch0 = *ps;
            }
            if (ch0 == '=' as c_char) {
                scan_stat = 1;
            } else {
                if (ocnt < 1) {
                    to_out = true;
                } else {
                    unsafe {
                        *pd = ch0;
                        pd = pd + 1;
                    }
                    ocnt -= 1;
                }
            }
        }
        if ((!to_out) && (entered0 || entered1)) {
            var ch1: c_char = 0;
            var lbchars_null: bool = false;
            unsafe {
                ch1 = *ps;
                lbchars_null = ((*inst).lbchars == null);
            }
            if ((ch1 == ' ' as c_char) || (ch1 == '\t' as c_char)) {
            } else if (lbchars_null && (lb_cnt == 0) && (ch1 == '\r' as c_char)) {
                lb_cnt += 1;
                scan_stat = 5;
                skip_rest = true;
            } else if (lbchars_null && (lb_cnt == 0) && (ch1 == '\n' as c_char)) {
                scan_stat = 0;
                skip_rest = true;
            }
        }
        if ((!to_out) && (!skip_rest) && (entered0 || entered1 || entered2)) {
            if (icnt == 0) { to_out = true; }
        }
        if ((!to_out) && (!skip_rest) && (entered0 || entered1 || entered2)) {
            unsafe {
                ps = ps + 1;
            }
            icnt -= 1;
        }
        if (to_out) { looping = false; }
    }
    unsafe {
        *in_pp = ps as ptr const c_char;
    }
    return php_conv_err_t.PHP_CONV_ERR_SUCCESS;
}
fn php_conv_qprint_decode_ctor(inst: ptr php_conv_qprint_decode, lbchars: ptr const c_char, lbchars_len: usize, lbchars_dup: i32, persistent: i32) -> php_conv_err_t {
    unsafe {
        (*inst)._super.convert_op = php_conv_qprint_decode_convert;
    }
    return php_conv_err_t.PHP_CONV_ERR_SUCCESS;
}
struct php_convert_filter_s { cd: ptr php_conv }
type php_convert_filter = php_convert_filter_s;
fn php_conv_open(conv_mode: i32, options: ptr const HashTable, persistent: i32) -> ptr php_conv {
    var retval: ptr php_conv = null;
    match (conv_mode) {
        4 => {
            var lbchars: ptr c_char = null;
            var lbchars_len: usize = 0;
            if (lbchars != null) {
                var instp: ptr php_conv_qprint_decode = null;
                unsafe {
                    instp = retval as ptr php_conv_qprint_decode;
                }
                var ctor_res: php_conv_err_t = php_conv_qprint_decode_ctor(instp, lbchars as ptr const c_char, lbchars_len, 1, persistent);
            }
        }
        default => { }
    }
    return retval;
}
fn php_convert_filter_ctor(inst: ptr php_convert_filter, conv_mode: i32, conv_opts: ptr const HashTable, filtername: ptr const c_char, persistent: i32) -> i32 {
    var cdv: ptr php_conv = php_conv_open(conv_mode, conv_opts, persistent);
    unsafe {
        (*inst).cd = cdv;
    }
    return 0;
}
fn strfilter_convert_filter(stream: ptr php_stream, thisfilter: ptr php_stream_filter, buckets_in: ptr php_stream_bucket_brigade, bytes_consumed: ptr usize, flags: i32) -> php_stream_filter_status_t {
    return php_stream_filter_status_t.PSFS_ERR_FATAL;
}
fn strfilter_convert_dtor(thisfilter: ptr php_stream_filter) -> void { }
fn strfilter_convert_create(filtername: ptr const c_char, filterparams: ptr _zval_struct, persistent: i32) -> ptr php_stream_filter {
    var inst: ptr php_convert_filter = null;
    var copts: ptr const HashTable = null;
    unsafe {
        if (filterparams != null) {
            copts = (*filterparams).value.ht as ptr const HashTable;
        }
    }
    var ctor_res: i32 = php_convert_filter_ctor(inst, 0, copts, filtername, persistent);
    return null;
}
var strfilter_convert_ops: php_stream_filter_ops_s = php_stream_filter_ops_s { filter: strfilter_convert_filter, dtor: strfilter_convert_dtor, label: "convert.*" };
var strfilter_convert_factory: php_stream_filter_factory_s = php_stream_filter_factory_s { create_filter: strfilter_convert_create };
struct std_filter_entry { ops: ptr php_stream_filter_ops_s, factory: ptr php_stream_filter_factory_s }
var standard_filters: [1]std_filter_entry = [std_filter_entry { ops: null, factory: null }];
fn zm_startup_standard_filters(typev: i32, module_number: i32) -> i32 {
    unsafe {
        standard_filters[0 as usize].ops = (&strfilter_convert_ops) as ptr php_stream_filter_ops_s;
        standard_filters[0 as usize].factory = (&strfilter_convert_factory) as ptr php_stream_filter_factory_s;
    }
    var i: i32 = 0;
    while (true) {
        var opsp: ptr php_stream_filter_ops_s = null;
        unsafe {
            opsp = standard_filters[i as usize].ops;
        }
        if (opsp == null) { break; }
        i += 1;
    }
    return 0;
}
