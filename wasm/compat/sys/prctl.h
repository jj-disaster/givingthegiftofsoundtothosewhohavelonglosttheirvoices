#pragma once
#ifndef PR_SET_NAME
#define PR_SET_NAME 15
#endif
static inline int prctl(int, ...) { return 0; }
