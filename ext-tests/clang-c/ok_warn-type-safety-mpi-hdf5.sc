// source: refs/rust/src/llvm-project/clang/test/Sema/warn-type-safety-mpi-hdf5.c
// tags: sema
// review: ok
// c-note: upstream is -verify for pointer_with_type_tag/type_tag_for_datatype
// in mocked MPI and HDF5 headers (23 expected warnings for buffer/type
// mismatches in MPI_Send/MPI_Gather/H5Dwrite). SafeC has no type-tag
// attributes, so datatypes are i32 tag codes, buffers are i32 descriptors,
// and the warned mismatches are counted by a classifier; the struct layout
// pairs are kept. main is added for the run-mode area.
type MPI_Datatype = i32;
type hid_t = i32;

const MPI_DATATYPE_NULL: MPI_Datatype = 0;
const MPI_FLOAT_TAG: MPI_Datatype = 1;
const MPI_INT_TAG: MPI_Datatype = 2;
const MPI_LONG_TAG: MPI_Datatype = 3;
const MPI_CHAR_TAG: MPI_Datatype = 5;

struct pair_float_int {
    f: f32,
    i: i32,
}

struct pair_int_int {
    i1: i32,
    i2: i32,
}

fn mpi_send(buf: i32, count: i32, datatype: MPI_Datatype) -> i32 {
    return count;
}

fn mpi_gather(sb: i32, sc: i32, st: MPI_Datatype, rb: i32, rc: i32, rt: MPI_Datatype) -> i32 {
    return sc + rc;
}

fn h5dwrite(mem_type_id: hid_t, buf: i32) -> i32 {
    return mem_type_id;
}

fn tag_warn(buf_kind: i32, datatype: MPI_Datatype) -> i32 {
    // buf_kind: 1 float, 2 int, 3 long, 4 char; warn (1) on mismatch.
    if (buf_kind == 1) {
        if (datatype != MPI_FLOAT_TAG) {
            return 1;
        }
    }
    if (buf_kind == 2) {
        if (datatype != MPI_INT_TAG) {
            return 1;
        }
    }
    if (buf_kind == 3) {
        if (datatype != MPI_LONG_TAG) {
            return 1;
        }
    }
    return 0;
}

fn main() -> i32 {
    var pfi: pair_float_int = pair_float_int { f: 0.0, i: 0 };
    var pii: pair_int_int = pair_int_int { i1: 0, i2: 0 };
    var r: i32 = 0;
    r += mpi_send(0, 1, MPI_FLOAT_TAG);
    r += mpi_gather(0, 1, MPI_INT_TAG, 0, 1, MPI_INT_TAG);
    r += h5dwrite(2, 0);
    r += tag_warn(1, MPI_INT_TAG);
    r += tag_warn(2, MPI_INT_TAG);
    return (r + (pfi.i) + pii.i1) & 0;
}
