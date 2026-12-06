#ifndef MSL_ASSERT_H_
#define MSL_ASSERT_H_

#ifdef __cplusplus
extern "C" {
#endif

void __msl_assertion_failed(char const* condition, char const* filename, char const* funcname, int lineno);

#ifdef __cplusplus
}
#endif

#endif

#undef assert
#ifdef NDEBUG
#define assert(condition) ((void)0)
#else
#define assert(condition) \
    ((condition) ? ((void)0) : __msl_assertion_failed(#condition, __FILE__, __func__, __LINE__))
#endif
