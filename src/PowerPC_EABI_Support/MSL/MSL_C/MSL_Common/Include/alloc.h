#ifndef _MSL_COMMON_ALLOC_H
#define _MSL_COMMON_ALLOC_H

#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct __mem_pool {
    void* reserved[14];
} __mem_pool;

void* malloc(size_t size);
void free(void* ptr);
void* realloc(void* ptr, size_t size);
void* calloc(size_t nmemb, size_t size);

void* __pool_alloc(__mem_pool* pool, size_t size);
void __pool_free(__mem_pool* pool, void* ptr);
void* __pool_realloc(__mem_pool* pool, void* ptr, size_t size);
void* __pool_alloc_clear(__mem_pool* pool, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_ALLOC_H */
