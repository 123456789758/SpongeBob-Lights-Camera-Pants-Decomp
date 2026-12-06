#ifndef _MSL_COMMON_QSORT_H
#define _MSL_COMMON_QSORT_H

#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*_compare_function)(const void*, const void*);

void qsort(void* table_base, size_t num_members, size_t member_size,
           _compare_function compare_members);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_QSORT_H */
