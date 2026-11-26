// Minimal <errno.h>, only exists because math_err.c sets errno on
// overflow/underflow/domain errors. Nothing in this codebase reads
// errno, it just needs to exist and link.
#pragma once

extern int errno;

#define EDOM   33
#define ERANGE 34
