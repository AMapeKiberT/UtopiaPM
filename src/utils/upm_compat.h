#ifndef UPM_COMPAT_H
#define UPM_COMPAT_H

#include <limits.h>

#ifndef PATH_MAX
#  ifdef MAXPATHLEN
#    define PATH_MAX MAXPATHLEN
#  else
#    define PATH_MAX 4096
#  endif
#endif

#endif /* UPM_COMPAT_H */
