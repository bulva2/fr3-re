/* Forced into every file (-fi in tools/match.py). In the original every file's _BSS starts on 16 bytes, which the compiler only does for a file
   that has seen a typedef with a double or an __int64 in it, used or not. So all of them included some common header with one, perhaps the
   Windows headers with LARGE_INTEGER; which one is not known. Every declaration here counts as one of the 25 symbols of a block, which
   decide the order of each file's globals (CLAUDE.md), so there have to be exactly 25. */
typedef __int64 COMMON_1;
typedef int COMMON_2;
typedef int COMMON_3;
typedef int COMMON_4;
typedef int COMMON_5;
typedef int COMMON_6;
typedef int COMMON_7;
typedef int COMMON_8;
typedef int COMMON_9;
typedef int COMMON_10;
typedef int COMMON_11;
typedef int COMMON_12;
typedef int COMMON_13;
typedef int COMMON_14;
typedef int COMMON_15;
typedef int COMMON_16;
typedef int COMMON_17;
typedef int COMMON_18;
typedef int COMMON_19;
typedef int COMMON_20;
typedef int COMMON_21;
typedef int COMMON_22;
typedef int COMMON_23;
typedef int COMMON_24;
typedef int COMMON_25;
