/* Object-like macros whose bodies cast an integer to a function pointer type they write out, as macOS's sys/signal.h has
   `#define SIG_IGN (void (*)(int))1` and `#define SIG_ERR ((void (*)(int))-1)` (c_macro_casts_to_function_pointers.kpp). */
typedef void (*spec_handler)(int);
#define SPEC_SIG_DFL (void (*)(int))0
#define SPEC_SIG_IGN (void (*)(int))1
#define SPEC_SIG_ERR ((void (*)(int))-1)
#define SPEC_NO_COUNTER ((int (*)(void))0)
static inline spec_handler spec_signal(int which, spec_handler handler) { return which == 13 && handler == SPEC_SIG_IGN ? SPEC_SIG_DFL : SPEC_SIG_ERR; }
static inline int spec_count(int (*counter)(void)) { return counter == SPEC_NO_COUNTER ? -1 : counter(); }
