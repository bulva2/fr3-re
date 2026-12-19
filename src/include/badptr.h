/* IsBadHugeWritePtr, kept out of windows.h: one more declaration there moves other files' BSS. Header name is ours. */
#ifndef BADPTR_H
#define BADPTR_H

#include <windows.h>

BOOL WINAPI IsBadHugeWritePtr(void *lp, UINT ucb);

#endif
