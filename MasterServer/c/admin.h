// The page where the owner makes and revokes keys. It is served on its own port
// that listens on this machine only (ADMIN_PORT on 127.0.0.1): it is reached
// through an SSH tunnel (scripts/admin-ui.sh), then asks for the passcode.

#pragma once

#include "api.h"

void ms_admin_route(struct ms_req *, struct ms_res *);
// reads a passcode on stdin and prints what goes into ADMIN_PASSCODE_HASH
int ms_admin_hash_passcode();
