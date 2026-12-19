// q: Q65 Q67
// A header outside the C99 table (Q73) is translated through the C
// compiler's own include search (Q65 source 1), so its declarations resolve
// under the qualifier.
use u = cinclude(unistd.h);

fn use_write(fd: c_int, p: ptr const void, n: usize) -> c_ssize {
    return unsafe { u.write(fd, p, n) };
}
