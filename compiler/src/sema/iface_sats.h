#ifndef SC_SEMA_IFACE_SATS_H
#define SC_SEMA_IFACE_SATS_H

#include "sema/sema.h"

/* the `@sats` section of the `.crafti` interface (Requirement 27).
   `iface_sats_register` installs the section's writer and reader in the resolver's
   registry (`iface_register_kind`); `iface_sats_attach` turns the records a
   just-loaded interface queued into implementation-table entries flagged
   `imported`, so they precede the importing unit's own coherence check. */

int      iface_sats_register(void);
uint32_t iface_sats_attach(Sema *s, struct Module *m);

#endif
