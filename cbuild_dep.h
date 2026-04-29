#ifndef CBUILD_DEP_H
#define CBUILD_DEP_H

#include <stdbool.h>

// Parses a `.d` file at [depfile] and checks if any dependencies listed are newer than [filename]
bool cbuild_dep_needs_rebuild(const char *filename, const char *depfile);

#if defined(CBUILD_NO_PREFIX)
    #define needs_rebuild cbuild_dep_needs_rebuild
#endif // CBUILD_NO_PREFIX

#if defined(CBUILD_IMPLEMENTATION)
bool cbuild_dep_needs_rebuild(const char *filename, const char *depfile)
{
    return true;
}
#endif // CBUILD_IMPLEMENTATION

#endif // CBUILD_DEP_H
