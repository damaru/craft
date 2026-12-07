// tensor.sc: an illustrative strided N-d view over borrowed memory, written the way
// a std/tensor could be. Not compiled. It is a stress test of the spec, see
// spec/proposals/tensor-view-stress-test.md. Lines marked [GAP n] are places where
// the current spec does not give a definite answer.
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
    base: ptr(T),            // [GAP 1] no field mentions `a` except through a borrow type
    len: usize,              //         a lifetime parameter with no borrow field: allowed? variance?
    dims: [R]usize,
    strides: [R]usize,
    offset: usize,
}

// [GAP 2] Send for a view whose safety rests on library invariants, as for Mutex(T).
unsafe satisfy(a: lifetime, T: type, const R: u64) Send(TensorViewMut(a, T, R)) where Send(T) { }

fn offset_of(R: u64)(strides: ref([R]usize), idx: ref([R]usize), base: usize) -> usize {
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

satisfy(a: lifetime, T: type, const R: u64) Index(TensorView(a, T, R), [R]usize, T) where Copy(T) {
    const get = TensorView(a, T, R).get;
}

// A view that drops one axis: rank R becomes R - 1.
// [GAP 3] `R - 1` in a type argument: Q83 allows constant expressions of const parameters
// in array lengths, rules.md G.5 allows pure calls in types. Is plain arithmetic on a
// const parameter accepted in a *type argument of a struct* under monomorphisation?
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
    var lo = self;   // [GAP 4] moving out of `self` and copying a mut-bearing struct: written as a bitwise copy in unsafe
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
        start fill_scaled(top, k);        // captures a mut-bearing view: needs Send (GAP 2)
        start fill_scaled(bottom, k);
    }
}

// A kernel over two exclusive views. With the restrict proposal both pointers are
// `restrict`; that is sound although they share one base address, because C99 restrict
// is about the *elements accessed*, and the two views access disjoint elements.
fn fill_scaled(a: lifetime, m: TensorViewMut(a, f32, 2), k: f32) -> Result((), ()) {
    for i in 0..m.dims[0] {
        for j in 0..m.dims[1] {
            // ... m.base[offset + i*s0 + j*s1] *= k;  (through get_mut in the real code)
        }
    }
    return Ok(());
}
