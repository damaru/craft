// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48596.c
// tags: portable c89
// c-note: the anonymous enum becomes named i32 consts. The empty
// c-note: NrrdKernel struct stays empty. Field reads/writes through
// c-note: pointers are in unsafe; the C double-to-int conversions
// c-note: when storing into samples are explicit as casts. The
// c-note: uninitialized Info *info is null here (compile-only test).
const nrrdCenterUnknown: i32 = 0;
const nrrdCenterNode: i32 = 1;
const nrrdCenterCell: i32 = 2;
const nrrdCenterLast: i32 = 3;
struct NrrdAxis {
    size: i32,
    center: i32
}
struct Nrrd {
    dim: i32,
    axis: [10]NrrdAxis
}
struct NrrdKernel { }
struct Info {
    kernel: [10]ptr const NrrdKernel,
    samples: [10]i32
}
extern "C" {
    fn _nrrdCenter(c: i32) -> i32;
}
fn foo(nout: ptr Nrrd, nin: ptr const Nrrd, kernel: ptr const NrrdKernel, parm: ptr const f64, samples: ptr const i32, scalings: ptr const f64) -> void {
    var info: ptr Info = null;
    var dimv: i32 = 0;
    unsafe {
        dimv = (*nin).dim;
    }
    var d: i32 = 0;
    for (d = 0; d < dimv; d += 1) {
        unsafe {
            (*info).kernel[d as usize] = kernel;
        }
        if (samples != null) {
            var sv: i32 = 0;
            unsafe {
                sv = samples[d as usize];
                (*info).samples[d as usize] = sv;
            }
        } else {
            var axsize: i32 = 0;
            var axcenter: i32 = 0;
            unsafe {
                axsize = (*nin).axis[d as usize].size;
                axcenter = (*nin).axis[d as usize].center;
            }
            var center: i32 = _nrrdCenter(axcenter);
            var sval: f64 = 0.0;
            unsafe {
                sval = scalings[d as usize];
            }
            var res: i32 = 0;
            if (center == nrrdCenterCell) {
                res = ((axsize as f64) * sval) as i32;
            } else {
                res = (((axsize - 1) as f64) * sval + 1.0) as i32;
            }
            unsafe {
                (*info).samples[d as usize] = res;
            }
        }
    }
}
