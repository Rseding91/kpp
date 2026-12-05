/* For interop/c_macro_of_null_is_a_null_pointer.kpp: macros of NULL, as winhttp.h's `#define WINHTTP_NO_REFERER NULL`,
   which its functions take for a pointer parameter not given, and a macro of one of them. */
#include <stddef.h>
#define KPP_SPEC_NO_NAME NULL
#define KPP_SPEC_NO_LIST NULL
#define KPP_SPEC_NO_NAME_AGAIN KPP_SPEC_NO_NAME
static inline int given(const char* name, const char* const* list) { return (name ? 1 : 0) + (list ? 2 : 0); }
