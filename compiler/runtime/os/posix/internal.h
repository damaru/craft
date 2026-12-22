#ifndef SC_OS_POSIX_INTERNAL_H
#define SC_OS_POSIX_INTERNAL_H

/* Internal declarations shared by the posix OS binding sources.
   This header never leaks into generated code or the public runtime headers. */

#include <poll.h>
#include <stddef.h>
#include <stdint.h>

#include "craft_os.h"
#include "craft_thread.h"

/* Polling fallback slice for cancellation when no wake object can be made
   (bindings.md section 3.4; target field poll_interval_ms, default 10 ms).
   The build may override it with -DSC_OS_POLL_INTERVAL_MS=... */
#ifndef SC_OS_POLL_INTERVAL_MS
#define SC_OS_POLL_INTERVAL_MS 10u
#endif

/* ---- handle and file-kind helpers ---- */

#define SC_OS_FD(h) ((int)(h))
#define SC_OS_HANDLE(fd) ((sc_handle_t)(fd))
#define SC_OS_BAD_HANDLE ((sc_handle_t)-1)

/* Values stored in sc_stat.kind and sc_dirent.kind, in std/fs FileKind
   declaration order (File, Dir, Symlink, Other). */
#define SC_OS_FKIND_FILE 0
#define SC_OS_FKIND_DIR 1
#define SC_OS_FKIND_SYMLINK 2
#define SC_OS_FKIND_OTHER 3

/* ---- errno mapping and path conversion (s10) ---- */

/* Map a POSIX errno value to a negative -SC_E_* status. */
int sc_errmap(int err);

/* Copy (p, n) into a NUL-terminated path.  On POSIX the bytes pass through
   unchanged; an interior NUL is -SC_E_INVAL.  When n < stack_cap the copy
   lands in stack and *out == stack; otherwise *out is heap-allocated and the
   caller frees it (after checking *out != stack).  Returns SC_OK,
   -SC_E_INVAL or -SC_E_NOMEM. */
#define SC_PATHZ_STACK 4096
int sc_pathz(const uint8_t *p, size_t n, char *stack, size_t stack_cap,
             char **out);

/* ---- startup arguments (s12) ---- */

/* sc_os_init stores argc/argv verbatim; they live for the whole program. */
extern int sc_os_int_argc;
extern char **sc_os_int_argv;

/* ---- environment snapshot (s12 envsnap.c, read by s13) ---- */

struct sc_env_entry {
    const uint8_t *name;
    size_t name_len;
    const uint8_t *value;
    size_t value_len;
};

/* Copy the process environment once into immutable binding-owned storage.
   Called once by sc_os_init.  Entries without '=' are omitted; the storage
   is never freed or modified.  Allocation failure is fatal to startup. */
void sc_env_snapshot_init(void);

/* Return the snapshot array (NULL when empty) and store its entry count in
   *count when count is non-NULL. */
const struct sc_env_entry *sc_env_snapshot(size_t *count);

/* ---- wake object (s11 wake.c and wake_wait.c) ---- */

/* One wake object per task, kept in sc_task_slot().  It is either an eventfd
   (wfd == -1) or a self-pipe (fd read end, wfd write end).  The object is
   level-triggered and sticky: it is reset at the start of the next operation. */
struct sc_wake {
    int fd;
    int wfd;
};

/* Get or create the calling task's wake object from the task slot.  Returns
   NULL when no object can be created (for example descriptor exhaustion); the
   caller falls back to polling in SC_OS_POLL_INTERVAL_MS slices. */
struct sc_wake *sc_wake_get(void);

/* Cancel hook callback (void * argument is struct sc_wake *): make the wake
   object readable.  Safe to call from a cancellation hook. */
void sc_wake_signal(void *arg);

/* Clear the sticky wake state before a new operation. */
void sc_wake_reset(struct sc_wake *w);

/* Slot destructor (void * argument is struct sc_wake *): release the object. */
void sc_wake_destroy(void *arg);

/* Wait for readiness on one descriptor as a cancellation point (bindings.md
   section 3.4).  With cancellable != 0 it checks sc_task_cancelled() at entry
   without touching the OS, resets the wake object, registers sc_wake_signal
   with sc_task_on_cancel, caps the timeout by sc_task_budget_ms(), polls fd
   and the wake object, then unregisters the hook.  Returns SC_OK (with
   *revents filled), -SC_E_TIMEDOUT, or -SC_E_CANCELLED.  When w is NULL it
   polls in SC_OS_POLL_INTERVAL_MS slices, checking sc_task_cancelled()
   between slices when cancellable != 0. */
int sc_wake_wait(struct sc_wake *w, int fd, short events,
                 uint64_t timeout_ms, int has_timeout, int cancellable,
                 short *revents);

/* General form of sc_wake_wait over n pollfd entries.  fds[i].events is the
   input, fds[i].revents the output.  On SC_OK the index of the first ready
   entry is stored in *ready when ready is non-NULL.  Timeout, budget and
   cancellation rules match sc_wake_wait. */
int sc_wake_poll(struct sc_wake *w, struct pollfd *fds, size_t n,
                 uint64_t timeout_ms, int has_timeout, int cancellable,
                 size_t *ready);

/* ---- opaque storage layouts: directories and children ---- */

/* sc_dir_t (SC_DIR_SIZE bytes) holds directory iteration state (s22). */
struct sc_dir_impl {
    void *dir; /* DIR * from opendir(), NULL when unused */
    int fd;    /* optional raw directory descriptor, -1 when none */
    int eof;
    int err;
};
#define SC_DIR_IMPL(d) ((struct sc_dir_impl *)(void *)(d)->bytes)
typedef char sc_dir_impl_fits[sizeof(struct sc_dir_impl) <= SC_DIR_SIZE ? 1 : -1];

/* sc_child_t (SC_CHILD_SIZE bytes) holds a child process (s24, s25). */
struct sc_child_impl {
    long pid; /* pid_t */
    int pidfd;
    int reaped;
    int exited;   /* 1 with raw exit code, 0 with signal */
    int raw;      /* exit code or signal number */
    int signaled;
};
#define SC_CHILD_IMPL(c) ((struct sc_child_impl *)(void *)(c)->bytes)
typedef char sc_child_impl_fits[sizeof(struct sc_child_impl) <= SC_CHILD_SIZE ? 1 : -1];

/* ---- detached child reaping (s24 sc_proc_reap.c) ---- */

/* Reap finished detached children with waitpid(pid, WNOHANG).  Called at the
   start of every sc_proc_* entry point and by sc_proc_spawn. */
void sc_proc_reap(void);

/* Record a pid in the binding-owned detached table (sc_proc_detach). */
void sc_proc_track(long pid);

/* ---- signal table (s17 sigtab.c, used by s17 and s18) ---- */

/* Signal bits follow std/os Signal variant order:
   0 Interrupt, 1 Terminate, 2 Hangup, 3 Quit, 4 User1, 5 User2, 6 Alarm,
   7 WindowChange, 8 Pipe.  A set is a bitmask over these variant indices. */
#define SC_SIG_VARIANTS 9
#define SC_SIG_MAX 32

/* Map a Signal variant index to its host signal number, or 0 when the
   variant is out of range or unavailable on this target. */
int sc_sig_num(int sig);

/* Create a watch for a non-empty set of available variants.  Returns SC_OK
   and stores the table id (>= 0) in *id; -SC_E_INVAL for an empty set or an
   out-of-range bit; -SC_E_UNSUPPORTED for an unavailable signal; -SC_E_EXISTS
   when any named signal is already watched; -SC_E_NOMEM when the table is
   full.  Installs the library handler and remembers the previous
   dispositions; on error nothing is installed. */
int sc_sig_tab_add(unsigned set, int *id);

/* Destroy a watch: restore the previous dispositions exactly once and clear
   the slot.  Out-of-range or unused ids are ignored. */
void sc_sig_tab_remove(int id);

/* Nonzero when id names a live watch (range-checked and used). */
int sc_sig_tab_is_used(int id);

/* Pending variant bitset for a watch id (0 for an invalid id). */
unsigned sc_sig_tab_pending(int id);

/* Lowest pending variant index for a watch id, or -1 when none is pending. */
int sc_sig_tab_take(int id);

/* Self-pipe read descriptor used to wake a waiter when a watched signal is
   delivered, or -1 when none exists.  Drain after waking. */
int sc_sig_tab_wait_fd(void);
void sc_sig_tab_drain(void);

/* Occupancy queries for ignore/default/raw_install/raw_restore:
   is_watched/is_raw return nonzero when the variant is watched/raw-installed;
   raw_acquire returns SC_OK and marks the variant raw-installed, or
   -SC_E_EXISTS when watched or already raw-installed (or -SC_E_INVAL for an
   invalid variant); raw_release clears the mark and returns SC_OK, or
   -SC_E_INVAL for an invalid variant. */
int sc_sig_tab_is_watched(int sig);
int sc_sig_tab_is_raw(int sig);
int sc_sig_tab_raw_acquire(int sig);
int sc_sig_tab_raw_release(int sig);

#endif
