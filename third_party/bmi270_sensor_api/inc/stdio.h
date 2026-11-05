#pragma once
// This toolchain has no libc, so there's no real <stdio.h> to find.
// bmi2_defs.h includes it but never actually calls anything from it
// (no printf/scanf/FILE usage anywhere in the vendored library) --
// this empty stub just satisfies the #include rather than hand-editing
// Bosch's source.
