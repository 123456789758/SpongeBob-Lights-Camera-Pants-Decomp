#ifndef MSL_ALLOCA_H_
#define MSL_ALLOCA_H_

#ifdef __cplusplus
extern "C" {
#endif

void* __alloca(unsigned int);

#ifdef __cplusplus
}
#endif

#define alloca(x) __alloca(x)

#endif
