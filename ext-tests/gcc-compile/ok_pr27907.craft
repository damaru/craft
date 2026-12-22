// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr27907.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((packed)) on fann_neuron is dropped; the
// c-note: single f64 field has the same layout packed or not.
// c-note: last_layer is uninitialized in C and zero-initialized
// c-note: to null here. Pointer arithmetic and (*p).field
// c-note: accesses are inside unsafe.
type fann_type = f64;
struct fann_neuron {
    value: fann_type
}
struct fann_layer {
    last_neuron: ptr fann_neuron
}
struct fann {
    first_layer: ptr fann_layer
}
fn fann_run(ann: ptr fann, input: ptr fann_type) -> void {
    var layer_it: ptr fann_layer = null;
    var last_layer: ptr fann_layer = null;
    unsafe {
        layer_it = (*ann).first_layer + (1 as usize);
    }
    while (layer_it != last_layer) {
        unsafe {
            var prev: ptr fann_layer = layer_it - (1 as usize);
            var ln: ptr fann_neuron = (*prev).last_neuron - (1 as usize);
            (*ln).value = 1.0;
            layer_it = layer_it + (1 as usize);
        }
    }
}
