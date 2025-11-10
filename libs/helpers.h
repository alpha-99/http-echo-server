#ifndef _LIBS_HELPERS
#define _LIBS_HELPERS

#include "structs.h"

int calcFibonacci(int);
// 尾递归
int __calcFibTCO(int, int, int);
// 正常递归
int __calcFibRecursion(int);
int calcDigits(int);
int retrieveGETQueryIntValByKey(char*, const char*);
void wrapStrFromPTR(char*, size_t, const char*, const char*);
void setupServerSetting(int, const char**, serverSettings*);

#endif