// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011008-3.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: #if STACK_SIZE resolved to the else branch (VLEN 1235); the
// c-note: nested anonymous links struct is flattened into DB_TXNLIST fields
// c-note: le_next/le_prev; the field named type is renamed typ (keyword);
// c-note: the for-loop bound ternary is hoisted to lim since it is loop
// c-note: invariant; local el is zero-initialized for SafeC.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
enum DbTxnlistType { TXNLIST_DELETE, TXNLIST_LSN, TXNLIST_TXNID, TXNLIST_PGNO }
struct DB_LSN { file: c_uint, offset: c_uint }
struct TType { txnid: c_uint, generation: i32, aborted: i32 }
struct DType { flags: c_uint, fileid: i32, count: c_uint, fname: ptr c_char }
struct LType { ntxns: i32, maxn: i32, lsn_array: ptr DB_LSN }
struct PType { nentries: i32, maxentry: i32, fname: ptr c_char, fileid: i32, pgno_array: ptr void, uid: [20]c_uchar }
union UType { t: TType, d: DType, l: LType, p: PType }
struct DB_TXNLIST {
    typ: DbTxnlistType,
    le_next: ptr DB_TXNLIST,
    le_prev: ptr ptr DB_TXNLIST,
    u: UType
}
const VLEN: usize = 1235;

fn log_compare(a: ptr const DB_LSN, b: ptr const DB_LSN) -> i32 {
    return 1;
}

fn __db_txnlist_lsnadd(val: i32, elp: ptr DB_TXNLIST, lsnp: ptr DB_LSN, flags: c_uint) -> i32 {
    var v: i32 = val;
    unsafe {
        var lim: i32 = 1;
        if (flags & (1 as c_uint)) != 0 {
            lim = (*elp).u.l.ntxns;
        }
        var i: i32 = 0;
        while i < lim {
            var j: i32 = 0;
            var tmp: DB_LSN = DB_LSN { file: 0 as c_uint, offset: 0 as c_uint };
            v += 1;
            while j < (*elp).u.l.ntxns - 1 {
                if log_compare((&(*elp).u.l.lsn_array[j as usize]) as ptr const DB_LSN, (&(*elp).u.l.lsn_array[(j + 1) as usize]) as ptr const DB_LSN) < 0 {
                    tmp = (*elp).u.l.lsn_array[j as usize];
                    (*elp).u.l.lsn_array[j as usize] = (*elp).u.l.lsn_array[(j + 1) as usize];
                    (*elp).u.l.lsn_array[(j + 1) as usize] = tmp;
                }
                j += 1;
            }
            i += 1;
        }
        *lsnp = (*elp).u.l.lsn_array[0 as usize];
        return v;
    }
}

fn main() -> i32 {
    var el: DB_TXNLIST = DB_TXNLIST {
        typ: DbTxnlistType.TXNLIST_DELETE, le_next: null, le_prev: null,
        u: UType { l: LType { ntxns: 0, maxn: 0, lsn_array: null } }
    };
    var lsn: DB_LSN = DB_LSN { file: 0 as c_uint, offset: 0 as c_uint };
    var lsn_a: [VLEN]DB_LSN = [DB_LSN { file: 0 as c_uint, offset: 0 as c_uint }, ..];
    unsafe {
        el.u.l.ntxns = (VLEN as i32) - 1;
        el.u.l.lsn_array = (&lsn_a[0]) as ptr DB_LSN;
    }
    unsafe {
        if __db_txnlist_lsnadd(0, (&el) as ptr DB_TXNLIST, (&lsn) as ptr DB_LSN, 0 as c_uint) != 1 {
            abort();
        }
        if __db_txnlist_lsnadd(0, (&el) as ptr DB_TXNLIST, (&lsn) as ptr DB_LSN, 1 as c_uint) != (VLEN as i32) - 1 {
            abort();
        }
    }
    exit(0);
    return 0;
}
