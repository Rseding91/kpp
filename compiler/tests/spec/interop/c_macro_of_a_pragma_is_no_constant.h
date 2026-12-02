/* For interop/c_macro_of_a_pragma_is_no_constant.kpp: CoreFoundation's CFBase.h opens and closes regions
   of its headers with macros that are pragmas. */
#define REGION_OPEN _Pragma("clang arc_cf_code_audited begin")
#define REGION_CLOSE _Pragma("clang arc_cf_code_audited end")
#define SEVEN (3 + 4)
#define TWICE(x) ((x) * 2)
#define FOURTEEN TWICE(SEVEN)
REGION_OPEN
enum { regionValue = 5 };
REGION_CLOSE
