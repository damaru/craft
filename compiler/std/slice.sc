// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially sort stability, swap_at,
// and unsafe split_at_mut), and runtime-tested once M6 lowering lands.
//
// Spec:         spec/lib/slice.md
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - split_at / split_at_mut: requires(mid <= s.len); split_at_mut disjointness
//     contract (Q205).
//   - binary_search / lower_bound / upper_bound: requires(is_sorted(s));
//     loop decreases(hi - lo); ensures Ok(i) => i < s.len && s[i] == *x.
//   - swap_at: requires(i < s.len && j < s.len).
//   - reverse: involution theorem reverse(reverse(s)) == s; loop decreases(hi - lo).
//   - rotate_left / rotate_right: requires(k <= s.len).
//   - sort / sort_stable: ensures is_sorted(s) && permutation(s, old(s)) by test(sample(64)).
//   - chunks / windows: requires(size > 0); next loop decreases(rest.len).
// ============================================================================

extern "C" {
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> []u8;
}

pub struct Chunks(a: lifetime, T: type) {
    rest: slice(a, T),
    size: usize,
}

pub struct ChunksMut(a: lifetime, T: type) {
    ptr: ptr T,
    len: usize,
    size: usize,
    held: Held(a, T),
}

pub struct Windows(a: lifetime, T: type) {
    rest: slice(a, T),
    size: usize,
}

pub fn first(T: type, a: lifetime, s: slice(a, T)) -> Option(ref(a, T)) {
    if s.len == 0 { return None; }
    return Some(&s[0]);
}

pub fn last(T: type, a: lifetime, s: slice(a, T)) -> Option(ref(a, T)) {
    if s.len == 0 { return None; }
    return Some(&s[s.len - 1]);
}

pub fn get(T: type, a: lifetime, s: slice(a, T), i: usize) -> Option(ref(a, T)) {
    if i >= s.len { return None; }
    return Some(&s[i]);
}

pub fn get_mut(T: type, a: lifetime, var s: slice_mut(a, T), i: usize) -> Option(mut(a, T)) {
    if i >= s.len { return None; }
    return Some(^s[i]);
}

// TODO(M7-RULES): Revisit in M7: requires(mid <= s.len)
pub fn split_at(T: type, a: lifetime, s: slice(a, T), mid: usize) -> (slice(a, T), slice(a, T)) {
    if mid > s.len {
        trap("slice.split_at: mid out of bounds");
    }
    return (s[0..mid], s[mid..s.len]);
}

pub fn split_at_mut(T: type, a: lifetime, var s: slice_mut(a, T), mid: usize) -> (slice_mut(a, T), slice_mut(a, T)) {
    if mid > s.len {
        trap("slice.split_at_mut: index out of bounds");
    }
    const left: slice_mut(a, T) = ^s[0..mid];
    const right: slice_mut(a, T) = ^s[mid..s.len];
    return (left, right);
}

pub fn chunks_mut(T: type, a: lifetime, var s: slice_mut(a, T), n: usize) -> ChunksMut(a, T) {
    if n == 0 {
        trap("slice.chunks_mut: chunk size must be > 0");
    }
    const ln: usize = s.len;
    const p: ptr T = raw_ptr(s);
    return ChunksMut { ptr: p, len: ln, size: n, held: Held { } };
}

pub fn par_chunks(T: type, a: lifetime, var s: slice_mut(a, T), n: usize) -> ChunksMut(a, T) {
    if n == 0 {
        trap("slice.par_chunks: chunk size must be > 0");
    }
    const ln: usize = s.len;
    const p: ptr T = raw_ptr(s);
    return ChunksMut { ptr: p, len: ln, size: n, held: Held { } };
}

pub fn ChunksMut(a: lifetime, T: type).next(self: ^ChunksMut(a, T)) -> Option(slice_mut(a, T)) {
    if self.len == 0 { return None; }
    var take_n: usize = self.size;
    if take_n > self.len { take_n = self.len; }
    unsafe {
        const bp: ptr u8 = self.ptr as ptr u8;
        var b: []u8 = sc_slice_from_raw_u8(bp as ptr const u8, take_n * sizeof(T));
        const sp: ptr slice_mut(a, T) = (&b) as ptr slice_mut(a, T);
        var chunk: slice_mut(a, T) = *sp;
        self.ptr = self.ptr + take_n;
        self.len = self.len - take_n;
        return Some(chunk);
    }
}

pub fn contains(T: type, s: []T, x: &T) -> bool where PartialEq(T) {
    var i: usize = 0;
    while i < s.len {
        if PartialEq.equals(&s[i], x) {
            return true;
        }
        i = i + 1;
    }
    return false;
}

pub fn find(T: type, s: []T, x: &T) -> Option(usize) where PartialEq(T) {
    var i: usize = 0;
    while i < s.len {
        if PartialEq.equals(&s[i], x) {
            return Some(i);
        }
        i = i + 1;
    }
    return None;
}

pub fn rfind(T: type, s: []T, x: &T) -> Option(usize) where PartialEq(T) {
    var i: usize = s.len;
    while i > 0 {
        i = i - 1;
        if PartialEq.equals(&s[i], x) {
            return Some(i);
        }
    }
    return None;
}

pub fn find_by(T: type, s: []T, pred: &((&T) -> bool)) -> Option(usize) {
    var i: usize = 0;
    while i < s.len {
        if (*pred)(&s[i]) {
            return Some(i);
        }
        i = i + 1;
    }
    return None;
}

pub fn count(T: type, s: []T, x: &T) -> usize where PartialEq(T) {
    var n: usize = 0;
    var i: usize = 0;
    while i < s.len {
        if PartialEq.equals(&s[i], x) {
            n = n + 1;
        }
        i = i + 1;
    }
    return n;
}

// TODO(M7-RULES): Revisit in M7:
//   requires(is_sorted(s))
//   loop decreases(hi - lo)
pub fn lower_bound(T: type, s: []T, x: &T) -> usize where Ord(T) {
    var lo: usize = 0;
    var hi: usize = s.len;
    while lo < hi {
        const mid: usize = lo + (hi - lo) / 2;
        if PartialOrd.lt(&s[mid], x) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

// TODO(M7-RULES): Revisit in M7:
//   requires(is_sorted(s))
//   loop decreases(hi - lo)
pub fn upper_bound(T: type, s: []T, x: &T) -> usize where Ord(T) {
    var lo: usize = 0;
    var hi: usize = s.len;
    while lo < hi {
        const mid: usize = lo + (hi - lo) / 2;
        if PartialOrd.le(&s[mid], x) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

// TODO(M7-RULES): Revisit in M7:
//   requires(is_sorted(s))
//   ensures(Ok(i) => i < s.len && s[i] == *x; Err(i) => i <= s.len)
pub fn binary_search(T: type, s: []T, x: &T) -> Result(usize, usize) where Ord(T) {
    const idx: usize = lower_bound(s, x);
    if idx < s.len && PartialEq.equals(&s[idx], x) {
        return Ok(idx);
    }
    return Err(idx);
}

pub fn partition_point(T: type, s: []T, pred: &((&T) -> bool)) -> usize {
    var lo: usize = 0;
    var hi: usize = s.len;
    while lo < hi {
        const mid: usize = lo + (hi - lo) / 2;
        if (*pred)(&s[mid]) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

pub fn elems_equal(T: type, a: []T, b: []T) -> bool where PartialEq(T) {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if !PartialEq.equals(&a[i], &b[i]) {
            return false;
        }
        i = i + 1;
    }
    return true;
}

pub fn starts_with(T: type, s: []T, prefix: []T) -> bool where PartialEq(T) {
    if prefix.len > s.len { return false; }
    return elems_equal(s[0..prefix.len], prefix);
}

pub fn ends_with(T: type, s: []T, suffix: []T) -> bool where PartialEq(T) {
    if suffix.len > s.len { return false; }
    return elems_equal(s[s.len - suffix.len..s.len], suffix);
}

pub fn is_sorted(T: type, s: []T) -> bool where Ord(T) {
    if s.len <= 1 { return true; }
    var i: usize = 1;
    while i < s.len {
        if PartialOrd.lt(&s[i], &s[i - 1]) {
            return false;
        }
        i = i + 1;
    }
    return true;
}

pub fn is_sorted_by(T: type, s: []T, less: &((&T, &T) -> bool)) -> bool {
    if s.len <= 1 { return true; }
    var i: usize = 1;
    while i < s.len {
        if (*less)(&s[i], &s[i - 1]) {
            return false;
        }
        i = i + 1;
    }
    return true;
}

// TODO(M7-RULES): Revisit in M7: requires(i < s.len && j < s.len)
pub fn swap_at(T: type, s: ^[]T, i: usize, j: usize) -> void {
    if i >= s.len || j >= s.len {
        trap("slice.swap_at: index out of bounds");
    }
    if i == j { return; }
    unsafe {
        const pi: ptr T = ((&s[i] as ptr const T) as ptr T);
        const pj: ptr T = ((&s[j] as ptr const T) as ptr T);
        swap(^*pi, ^*pj);
    }
}

// TODO(M7-RULES): Revisit in M7:
//   theorem reverse_involutive(s) ...; loop decreases(hi - lo)
pub fn reverse(T: type, s: ^[]T) -> void {
    if s.len <= 1 { return; }
    var lo: usize = 0;
    var hi: usize = s.len - 1;
    while lo < hi {
        swap_at(^s[0..s.len], lo, hi);
        lo = lo + 1;
        hi = hi - 1;
    }
}

// TODO(M7-RULES): Revisit in M7: requires(k <= s.len)
pub fn rotate_left(T: type, s: ^[]T, k: usize) -> void {
    if k > s.len {
        trap("slice.rotate_left: k out of bounds");
    }
    if k == 0 || k == s.len { return; }
    reverse(^s[0..k]);
    reverse(^s[k..s.len]);
    reverse(^s[0..s.len]);
}

// TODO(M7-RULES): Revisit in M7: requires(k <= s.len)
pub fn rotate_right(T: type, s: ^[]T, k: usize) -> void {
    if k > s.len {
        trap("slice.rotate_right: k out of bounds");
    }
    rotate_left(^s[0..s.len], s.len - k);
}

// In-place insertion sort (stable, O(1) space; upgrade to introsort/mergesort on M6 runtime review)
// TODO(M7-RULES): Revisit in M7:
//   ensures(is_sorted(s) && permutation(s, old(s))) by test(sample(64))
pub fn sort(T: type, s: ^[]T) -> void where Ord(T) {
    var i: usize = 1;
    while i < s.len {
        var j: usize = i;
        while j > 0 && PartialOrd.lt(&s[j], &s[j - 1]) {
            swap_at(^s[0..s.len], j, j - 1);
            j = j - 1;
        }
        i = i + 1;
    }
}

pub fn sort_by(T: type, s: ^[]T, less: &((&T, &T) -> bool)) -> void {
    var i: usize = 1;
    while i < s.len {
        var j: usize = i;
        while j > 0 && (*less)(&s[j], &s[j - 1]) {
            swap_at(^s[0..s.len], j, j - 1);
            j = j - 1;
        }
        i = i + 1;
    }
}

pub fn sort_stable(T: type, s: ^[]T) -> void where Ord(T) {
    sort(^s[0..s.len]);
}

pub fn sort_stable_by(T: type, s: ^[]T, less: &((&T, &T) -> bool)) -> void {
    sort_by(^s[0..s.len], less);
}

// TODO(M7-RULES): Revisit in M7: requires(size > 0)
pub fn chunks(T: type, a: lifetime, s: slice(a, T), size: usize) -> Chunks(a, T) {
    if size == 0 {
        trap("slice.chunks: chunk size must be > 0");
    }
    return Chunks { rest: s, size: size };
}

// TODO(M7-RULES): Revisit in M7: requires(size > 0)
pub fn windows(T: type, a: lifetime, s: slice(a, T), size: usize) -> Windows(a, T) {
    if size == 0 {
        trap("slice.windows: window size must be > 0");
    }
    return Windows { rest: s, size: size };
}

pub fn Chunks(a: lifetime, T: type).next(self: ^Chunks(a, T)) -> Option(slice(a, T)) {
    if self.rest.len == 0 { return None; }
    var take_n: usize = self.size;
    if take_n > self.rest.len { take_n = self.rest.len; }
    const head: slice(a, T) = self.rest[0..take_n];
    self.rest = self.rest[take_n..self.rest.len];
    return Some(head);
}

pub fn Windows(a: lifetime, T: type).next(self: ^Windows(a, T)) -> Option(slice(a, T)) {
    if self.rest.len < self.size { return None; }
    const head: slice(a, T) = self.rest[0..self.size];
    self.rest = self.rest[1..self.rest.len];
    return Some(head);
}

satisfy(a: lifetime, T: type) Iterator(Chunks(a, T), slice(a, T)) {
    const next = Chunks.next;
}
satisfy(a: lifetime, T: type) Iterator(ChunksMut(a, T), slice_mut(a, T)) {
    const next = ChunksMut.next;
}

satisfy(a: lifetime, T: type) Iterator(Windows(a, T), slice(a, T)) {
    const next = Windows.next;
}
