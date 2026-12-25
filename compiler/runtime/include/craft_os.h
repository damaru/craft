#ifndef SC_CRAFT_OS_H
#define SC_CRAFT_OS_H

#include "craft_base.h"
#include "craft_os_conf.h"

#define SC_OS_ABI 1

extern const int sc_os_abi_1;

#define SC_OK 0
#define SC_E_NOTFOUND 1
#define SC_E_PERMISSION 2
#define SC_E_EXISTS 3
#define SC_E_NOTDIR 4
#define SC_E_ISDIR 5
#define SC_E_NOTEMPTY 6
#define SC_E_INVAL 7
#define SC_E_INTR 8
#define SC_E_AGAIN 9
#define SC_E_TIMEDOUT 10
#define SC_E_PIPE 11
#define SC_E_CONNREFUSED 12
#define SC_E_CONNRESET 13
#define SC_E_ADDRINUSE 14
#define SC_E_ADDRNOTAVAIL 15
#define SC_E_UNSUPPORTED 16
#define SC_E_NOMEM 17
#define SC_E_CANCELLED 18
#define SC_E_OTHER 19
#define SC_NET_NOHOST 20
#define SC_NET_AGAIN 21
#define SC_NET_FAIL 22

#define SC_O_READ 1u
#define SC_O_WRITE 2u
#define SC_O_APPEND 4u
#define SC_O_TRUNC 8u
#define SC_O_CREATE 16u
#define SC_O_EXCL 32u

#define SC_STDIO_INHERIT 0
#define SC_STDIO_NULL 1
#define SC_STDIO_PIPED 2

#define SC_AF_INET 1
#define SC_AF_INET6 2

#define SC_OPT_NODELAY 1
#define SC_OPT_BROADCAST 2

typedef ptrdiff_t sc_handle_t;

typedef union { unsigned char bytes[SC_DIR_SIZE]; sc_max_align_t align; } sc_dir_t;
typedef union { unsigned char bytes[SC_CHILD_SIZE]; sc_max_align_t align; } sc_child_t;
typedef union { unsigned char bytes[SC_SIGSET_SIZE]; sc_max_align_t align; } sc_sigset_t;

typedef struct {
    uint64_t len;
    int kind;
    uint32_t mode;
    int64_t mtime_s;
    int64_t atime_s;
    int64_t ctime_s;
    uint32_t mtime_ns;
    uint32_t atime_ns;
    uint32_t ctime_ns;
    int has_m;
    int has_a;
    int has_c;
} sc_stat;

typedef struct {
    uint8_t name[1024];
    size_t nlen;
    int kind;
} sc_dirent;

typedef struct {
    const uint8_t *p;
    size_t n;
} sc_bytes;

typedef struct {
    sc_bytes prog;
    const sc_bytes *argv;
    size_t argc;
    const sc_bytes *env;
    size_t envc;
    sc_bytes dir;
    int has_dir;
    int stdio[3];
} sc_proc_spec;

typedef struct {
    int family;
    uint8_t addr[16];
    uint16_t port;
    uint32_t scope;
} sc_sockaddr;

void sc_os_init(int argc, char **argv);
size_t sc_os_argc(void);
const uint8_t *sc_os_argv(size_t i, size_t *len);
int sc_os_raw_error(void);
int sc_os_cwd(uint8_t *buf, size_t cap, size_t *need);
int sc_os_chdir(const uint8_t *p, size_t n);
int sc_os_exe_path(uint8_t *buf, size_t cap, size_t *need);
int sc_os_temp_dir(uint8_t *buf, size_t cap, size_t *need);
int sc_os_home_dir(uint8_t *buf, size_t cap, size_t *need);
uint32_t sc_os_pid(void);
int sc_os_hostname(uint8_t *buf, size_t cap, size_t *need);
size_t sc_os_parallelism(void);
int sc_os_entropy(uint8_t *buf, size_t n);
void sc_stdio_lock(void);
void sc_stdio_unlock(void);

/* Terminal binding (spec/bindings.md, std/readline). */
int sc_term_isatty(int fd, int *out);
int sc_term_enter_raw(int fd, void *saved, size_t *saved_len);
int sc_term_leave_raw(int fd, const void *saved, size_t saved_len);
int sc_term_size(int fd, uint32_t *cols, uint32_t *rows);
int sc_term_read(int fd, uint8_t *buf, size_t cap, uint64_t timeout_ms, size_t *got);
int sc_term_write(int fd, const uint8_t *buf, size_t len, size_t *wrote);
int sc_term_clear(int fd);

int sc_env_get(const uint8_t *k, size_t kn, const uint8_t **v, size_t *vn);
int sc_env_each(int (*cb)(void *, const uint8_t *, size_t, const uint8_t *, size_t), void *ctx);
int sc_env_set(const uint8_t *k, size_t kn, const uint8_t *v, size_t vn);
int sc_env_remove(const uint8_t *k, size_t kn);

int sc_sig_watch(unsigned set, int *id);
void sc_sig_unwatch(int id);
unsigned sc_sig_pending(int id);
int sc_sig_take(int id);
int sc_sig_wait(int id, uint64_t timeout_ms, int has_timeout);
int sc_sig_ignore(int sig);
int sc_sig_default(int sig);
int sc_sig_raise(int sig);
int sc_sig_raw_install(int sig, void (*h)(int), void **prev);
int sc_sig_raw_restore(int sig, void *prev);

int sc_fs_open(const uint8_t *p, size_t n, unsigned flags, unsigned mode, sc_handle_t *h);
int sc_fs_close(sc_handle_t h);
int sc_fs_dup(sc_handle_t h, sc_handle_t *out);
int sc_fs_read(sc_handle_t h, void *buf, size_t n, size_t *got, int cancellable);
int sc_fs_write(sc_handle_t h, const void *buf, size_t n, size_t *sent, int cancellable);
int sc_fs_pread(sc_handle_t h, void *buf, size_t n, uint64_t off, size_t *got, int cancellable);
int sc_fs_pwrite(sc_handle_t h, const void *buf, size_t n, uint64_t off, size_t *sent, int cancellable);
int sc_fs_seek(sc_handle_t h, int whence, int64_t off, uint64_t *pos);
int sc_fs_truncate(sc_handle_t h, uint64_t n);
int sc_fs_sync(sc_handle_t h, int data_only);
int sc_fs_is_regular(sc_handle_t h);
int sc_fs_stat(const uint8_t *p, size_t n, int follow, sc_stat *out);
int sc_fs_fstat(sc_handle_t h, sc_stat *out);
int sc_fs_mkdir(const uint8_t *p, size_t n, unsigned mode);
int sc_fs_remove_file(const uint8_t *p, size_t n);
int sc_fs_remove_dir(const uint8_t *p, size_t n);
int sc_fs_remove_tree(const uint8_t *p, size_t n);
int sc_fs_dir_open(const uint8_t *p, size_t n, sc_dir_t *d);
int sc_fs_dir_next(sc_dir_t *d, sc_dirent *e, int *done);
void sc_fs_dir_close(sc_dir_t *d);
int sc_fs_rename(const uint8_t *from, size_t from_n, const uint8_t *to, size_t to_n);
int sc_fs_copy(const uint8_t *from, size_t from_n, const uint8_t *to, size_t to_n, uint64_t *copied);
int sc_fs_link(const uint8_t *target, size_t target_n, const uint8_t *link, size_t link_n);
int sc_fs_symlink(const uint8_t *target, size_t target_n, const uint8_t *link, size_t link_n);
int sc_fs_readlink(const uint8_t *p, size_t n, uint8_t *buf, size_t cap, size_t *need);
int sc_fs_realpath(const uint8_t *p, size_t n, uint8_t *buf, size_t cap, size_t *need);
int sc_fs_chmod(const uint8_t *p, size_t n, unsigned mode);

int sc_proc_spawn(const sc_proc_spec *spec, sc_child_t *c, sc_handle_t pipes[3], uint32_t *pid);
int sc_proc_from_raw(uint32_t pid, sc_child_t *c);
int sc_proc_wait(sc_child_t *c, uint64_t timeout_ms, int has_timeout, int cancellable, int *raw, int *signaled);
int sc_proc_try_wait(sc_child_t *c, int *done, int *raw, int *signaled);
int sc_proc_kill(sc_child_t *c, int force);
void sc_proc_detach(sc_child_t *c);
int sc_io_wait_any(const sc_handle_t *hs, size_t n, uint64_t timeout_ms, int has_timeout, size_t *ready);
int sc_proc_system(const uint8_t *cmd, size_t n, int *raw);

int sc_net_listen(const sc_sockaddr *a, unsigned backlog, sc_handle_t *h, sc_sockaddr *bound);
int sc_net_accept(sc_handle_t h, uint64_t timeout_ms, int has_timeout, sc_handle_t *out, sc_sockaddr *peer);
int sc_net_connect(const sc_sockaddr *a, uint64_t timeout_ms, int has_timeout, sc_handle_t *out);
int sc_net_recv(sc_handle_t h, void *buf, size_t n, uint64_t timeout_ms, int has_timeout, size_t *got);
int sc_net_send(sc_handle_t h, const void *buf, size_t n, uint64_t timeout_ms, int has_timeout, size_t *sent);
int sc_net_udp_bind(const sc_sockaddr *a, sc_handle_t *h, sc_sockaddr *bound);
int sc_net_recvfrom(sc_handle_t h, void *buf, size_t n, uint64_t timeout_ms, int has_timeout, size_t *got, sc_sockaddr *from);
int sc_net_sendto(sc_handle_t h, const void *buf, size_t n, const sc_sockaddr *to, size_t *sent);
int sc_net_shutdown(sc_handle_t h, int how);
int sc_net_close(sc_handle_t h);
int sc_net_sockname(sc_handle_t h, sc_sockaddr *a);
int sc_net_peername(sc_handle_t h, sc_sockaddr *a);
int sc_net_setopt(sc_handle_t h, int opt, uint64_t v);
int sc_net_connect_udp(sc_handle_t h, const sc_sockaddr *a);
int sc_net_resolve(const uint8_t *host, size_t n, uint16_t port, sc_sockaddr *out, size_t cap, size_t *count);

int sc_time_mono(uint64_t *secs, uint32_t *nanos);
int sc_time_wall(int64_t *secs, uint32_t *nanos, uint32_t *res_ns);
int sc_time_local_offset(int64_t unix_secs, int *offset_min);

#endif
