// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr29250.c
// tags: portable c89
// c-note: sparse_feature_matrix[v] and features[f] are indexed
// c-note: through pointers inside unsafe; the inner loop bound is
// c-note: re-read into a temporary each iteration. fm is
// c-note: uninitialized in C and starts null here; the long long
// c-note: offset is cast to usize for the fm index.
struct TSparseEntry {
    feat_index: i32,
    entry: f64
}
struct TSparse {
    vec_index: i32,
    num_feat_entries: i32,
    features: ptr TSparseEntry
}
fn get_full_feature_matrix(sparse_feature_matrix: ptr TSparse, num_vec: i32) -> void {
    var fm: ptr f64 = null;
    for (var v: i32 = 0; v < num_vec; v += 1) {
        var f: i32 = 0;
        while (true) {
            var nfe: i32 = 0;
            unsafe {
                var sv0: TSparse = sparse_feature_matrix[v as usize];
                nfe = sv0.num_feat_entries;
            }
            if (!(f < nfe)) {
                break;
            }
            unsafe {
                var sv: TSparse = sparse_feature_matrix[v as usize];
                var se: TSparseEntry = sv.features[f as usize];
                var offs: c_longlong = (sv.vec_index as c_longlong) + (se.feat_index as c_longlong);
                fm[offs as usize] = se.entry;
            }
            f += 1;
        }
    }
}
