// Stub -- see string.h in this directory for why this needs to exist at
// all. The only PRIu32/PRIX32 uses in the vendored subset (dcd_dwc2.c)
// live inside TU_LOG(DWC2_DEBUG, ...) calls, which fully no-op with
// CFG_TUSB_DEBUG left undefined -- the macro's unused arguments (including
// these tokens) are never expanded, so they never need a definition.
#pragma once
