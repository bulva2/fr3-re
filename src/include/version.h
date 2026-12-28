/* version.h: VERSION(czech, international) picks a value by the version being built: #line VERSION(306, 302) "...". Bigger differences go
   into #ifdef FR3_INT blocks. Ours, the original has nothing like it. */
#ifndef VERSION_H
#define VERSION_H

#ifdef FR3_INT
#define VERSION(czech, international) international
#else
#define VERSION(czech, international) czech
#endif

#endif
