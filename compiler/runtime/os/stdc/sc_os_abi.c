#include "safec_os.h"
#include "safec_thread.h"

const int sc_os_abi_1 = SC_OS_ABI;

#if defined(__GNUC__) || defined(__clang__)
static const int *const sc_os_thread_abi_ref __attribute__((used)) = &sc_thread_abi_1;
#else
const int *const sc_os_thread_abi_ref = &sc_thread_abi_1;
#endif
