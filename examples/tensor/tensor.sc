// tensor.sc: an illustrative strided N-d view over borrowed memory, written the way
// a std/tensor could be. Not compiled. It is a stress test of the spec, see
// spec/proposals/tensor-view-stress-test.md. The gaps it found are resolved by Q205
// (spec/language.md Annex A); notes marked [GAP n, Q205] say how.
//
// Layout: element (i0, ..., iR-1) lives at data[offset + sum(ik * strides[k])].
// Row-major strides, transposes, slices and broadcasts (stride 0) are all views.

include(std/slice.sc);
include(std/vec.sc);

// Shared view. `data` is the whole buffer, so a shared view can be Copy and many may coexist.
pub struct TensorView(a: lifetime, T: type, const R: u64) {
    data: slice(a, T),
    dims: [R]usize,
    strides: [R]usize,
    offset: usize,
}

// Exclusive view. Two of these over ONE buffer must be able to coexist when they touch
// disjoint elements (column halves of a matrix, interleaved lanes).
// A `slice_mut(a, T)` of the whole buffer in each of them would be two overlapping
// exclusive borrows: legal to build in `unsafe`, but then the field says something false.
// What the type wants to say is "I hold the exclusive right to *some* elements of a".
pub struct TensorViewMut(a: lifetime, T: type, const R: u64) {
    held: Held(a, T),        // [GAP 1, Q205] the exclusive right for `a`: no data, not Copy, variance of mut(a, T)
    base: ptr(T),            //               (a lifetime parameter no field uses would be E332)
    len: usize,
    dims: [R]usize,
    strides: [R]usize,
    offset: usize,
}

// [GAP 2, Q205] Send for a view whose safety rests on library invariants, as for Mutex(T):
// an `unsafe satisfy`, justified by the range-disjointness contract (spec/memory.md §3).
unsafe satisfy(a: lifetime, T: type, const R: u64) Send(TensorViewMut(a, T, R)) where Send(T) { }

fn offset_of(const R: u64)(strides: ref([R]usize), idx: ref([R]usize), base: usize) -> usize {
    var o = base;
    for k in 0..R { o += idx[k] * strides[k]; }
    return o;
}

// Subscript with a multi-index. K = [R]usize, so `t[[i, j]]` works for R = 2.
pub fn TensorView(a: lifetime, T: type, const R: u64).get(self: ref(TensorView(a, T, R)), idx: [R]usize) -> T
    where Copy(T) requires(true)  // every idx[k] < dims[k] is checked by the body, trapping like slice indexing
{
    for k in 0..R { if idx[k] >= self.dims[k] { trap("index out of range"); } }
    return self.data[offset_of(R)(&self.strides, &idx, self.offset)];
}

// Index.has: bounds are enforced by the trap inside `get` (slice-indexing
// semantics), so every multi-index is a valid key for the precondition.
pub fn TensorView(a: lifetime, T: type, const R: u64).has(self: ref(TensorView(a, T, R)), idx: [R]usize) -> bool {
    return true;
}

satisfy(a: lifetime, T: type, const R: u64) Index(TensorView(a, T, R), [R]usize, T) where Copy(T) {
    const get = TensorView(a, T, R).get;
    const has = TensorView(a, T, R).has;
}

// A view that drops one axis: rank R becomes R - 1.
// [GAP 3, Q205] `R - 1` in a type argument: integer arithmetic on const parameters is a
// constant expression in type arguments, and equality is decided by normal form (G.5.5).
pub fn TensorView(a: lifetime, T: type, const R: u64).select(self: ref(TensorView(a, T, R)), axis: usize, at: usize)
    -> TensorView(a, T, R - 1)
    requires(axis < R) requires(at < self.dims[axis])
{
    var dims: [R - 1]usize = [0, ..];
    var strides: [R - 1]usize = [0, ..];
    var j = 0;
    for k in 0..R {
        if k != axis { dims[j] = self.dims[k]; strides[j] = self.strides[k]; j += 1; }
    }
    return TensorView(a, T, R - 1) {
        data: self.data, dims: dims, strides: strides,
        offset: self.offset + at * self.strides[axis],
    };
}

// Disjoint exclusive views of one buffer, the tensor analogue of split_at_mut.
// Safe API, `unsafe` body; the disjointness argument is in the doc comment of the real one.
pub fn TensorViewMut(a: lifetime, T: type, const R: u64)
    .split_axis_mut(self: TensorViewMut(a, T, R), axis: usize, mid: usize)
    -> (TensorViewMut(a, T, R), TensorViewMut(a, T, R))
    requires(axis < R) requires(mid <= self.dims[axis])
{
    var lo = self;   // [GAP 4, Q205] TensorViewMut is not Copy (Held): the real body makes `hi` as a bitwise
                     // copy inside `unsafe`, justified by the range-disjointness contract (spec/memory.md §3)
    var hi = self;
    lo.dims[axis] = mid;
    hi.dims[axis] = self.dims[axis] - mid;
    hi.offset = self.offset + mid * self.strides[axis];
    return (lo, hi);
}

// Data parallel update: each task gets a disjoint half. No locks, no unsafe in the caller.
pub fn scale_rows(a: lifetime, m: TensorViewMut(a, f32, 2), k: f32) {
    const (top, bottom) = m.split_axis_mut(0, m.dims[0] / 2);
    scope {
        start fill_scaled(top, k);        // captures a mut-bearing view: Send from the unsafe satisfy above (GAP 2)
        start fill_scaled(bottom, k);
    }
}

// A kernel over two exclusive views. Both pointers are `restrict` (Q201); that is sound although they share one base address, because C99 restrict
// is about the *elements accessed*, and the two views access disjoint elements.
fn fill_scaled(a: lifetime, m: TensorViewMut(a, f32, 2), k: f32) -> void {
    for i in 0..m.dims[0] {
        for j in 0..m.dims[1] {
            // ... m.base[offset + i*s0 + j*s1] *= k;  (through get_mut in the real code)
        }
    }
}
