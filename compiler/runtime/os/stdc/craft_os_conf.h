#ifndef SC_CRAFT_OS_CONF_H
#define SC_CRAFT_OS_CONF_H

#define SC_HAS_ARGS 1
#define SC_HAS_ENV_READ 1
#define SC_HAS_ENV 0
#define SC_HAS_CWD 0
#define SC_HAS_SIGNALS 1
#define SC_HAS_SIGNALS_POSIX 0
#define SC_HAS_ENTROPY 0
#define SC_HAS_FS_STDC 1
#define SC_HAS_FS 0
#define SC_HAS_SYMLINK 0
#define SC_HAS_PROCESS 0
#define SC_HAS_SHELL 1
#define SC_HAS_CLOCK_MONO 0
#define SC_HAS_CLOCK_WALL 1
#define SC_HAS_LOCAL_TZ 0
#define SC_HAS_NET 0
#define SC_HAS_TERM 0

#define SC_DIR_SIZE 64
#define SC_CHILD_SIZE 64
#define SC_SIGSET_SIZE 128

typedef char sc_os_conf_marker[1];

#endif
