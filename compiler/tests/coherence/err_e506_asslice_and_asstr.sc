// expect: E506 line 16
// q: Q139
// A type may satisfy AsSlice or AsStr, never both: the two views of range
// indexing are the one cross-requirement coherence pair.
struct S { data: [2]i32 }

fn s_as_slice(x: ref(S)) -> []i32 {
    return x.data[0..2];
}

fn s_as_str(x: ref(S)) -> str {
    return "ab";
}

satisfy AsSlice(S, i32) { const as_slice = s_as_slice; }
satisfy AsStr(S) { const as_str = s_as_str; }
