#!/bin/sh
# Trap preconditions of std/slice.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
fail=0
std_case ok_std_slice_trap_split_at "$F/err_std_slice_split_at.craft" --trap --err-has "slice.split_at: mid out of bounds" || fail=1
std_case ok_std_slice_trap_split_at_mut "$F/err_std_slice_split_at_mut.craft" --trap --err-has "slice.split_at_mut: index out of bounds" || fail=1
std_case ok_std_slice_trap_chunks_zero "$F/err_std_slice_chunks_zero.craft" --trap --err-has "slice.chunks: chunk size must be > 0" || fail=1
std_case ok_std_slice_trap_windows_zero "$F/err_std_slice_windows_zero.craft" --trap --err-has "slice.windows: window size must be > 0" || fail=1
std_case ok_std_slice_trap_chunks_mut_zero "$F/err_std_slice_chunks_mut_zero.craft" --trap --err-has "slice.chunks_mut: chunk size must be > 0" || fail=1
std_case ok_std_slice_trap_par_chunks_zero "$F/err_std_slice_par_chunks_zero.craft" --trap --err-has "slice.par_chunks: chunk size must be > 0" || fail=1
std_case ok_std_slice_trap_swap_at "$F/err_std_slice_swap_at.craft" --trap --err-has "slice.swap_at: index out of bounds" || fail=1
std_case ok_std_slice_trap_rotate_left "$F/err_std_slice_rotate_left.craft" --trap --err-has "slice.rotate_left: k out of bounds" || fail=1
std_case ok_std_slice_trap_rotate_right "$F/err_std_slice_rotate_right.craft" --trap --err-has "slice.rotate_right: k out of bounds" || fail=1
exit "$fail"
