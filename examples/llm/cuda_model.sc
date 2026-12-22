// cuda_model.sc: safe host wrapper around the CUDA backend in cuda_kernels.cu.
//
// This is the binding layer (like the stdlib modules): it contains the
// `unsafe` FFI calls and exposes an owning `CudaModel` with Drop.  The
// example driver, llm_cuda.sc, uses this API without any `unsafe`.

extern "C" {
    fn llm_cuda_create(path: ptr const u8, path_len: usize,
                       max_seq_len: usize, vocab_size: usize, padded_vocab_size: usize,
                       num_layers: usize, num_heads: usize, channels: usize,
                       t_max: usize, out_handle: ptr usize) -> c_int;
    fn llm_cuda_step(handle: usize, token: u32, pos: usize,
                     out_probs: ptr f32, out_len: usize) -> c_int;
    fn llm_cuda_destroy(handle: usize) -> void;
}

pub struct CudaModel {
    h: usize,
}

pub fn CudaModel.open(path: str, max_seq_len: usize, vocab_size: usize,
                      padded_vocab_size: usize, num_layers: usize,
                      num_heads: usize, channels: usize, t_max: usize)
    -> Result(CudaModel, i32) {
    var h: usize = 0;
    var rc: c_int = 0;
    unsafe {
        rc = llm_cuda_create(raw_ptr(path) as ptr const u8, path.len,
                             max_seq_len, vocab_size, padded_vocab_size,
                             num_layers, num_heads, channels, t_max,
                             ^h as ptr usize);
    }
    if rc != 0 {
        return Err(rc as i32);
    }
    return Ok(CudaModel { h: h });
}

pub fn CudaModel.step(self: ^CudaModel, token: u32, pos: usize,
                      probs: ^[]f32) -> Result(void, i32) {
    if self.h == 0 {
        return Err(-1);
    }
    const n: usize = probs.len;
    var rc: c_int = 0;
    unsafe {
        rc = llm_cuda_step(self.h, token, pos, raw_ptr(probs) as ptr f32, n);
    }
    if rc != 0 {
        return Err(rc as i32);
    }
    return Ok();
}

pub fn cuda_model_drop(self: ^CudaModel) -> void {
    if self.h != 0 {
        unsafe {
            llm_cuda_destroy(self.h);
        }
        self.h = 0;
    }
}

satisfy Drop(CudaModel) {
    const drop = cuda_model_drop;
}
