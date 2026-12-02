/* For interop/c_pragma_options_align_natural.kpp: Apple's alignment pragmas that change nothing. */
#pragma options align=power
typedef struct Powered { char c; double d; } Powered;
#pragma options align=reset
#pragma options align = natural
typedef struct Natural { char c; int v; } Natural;
#pragma options align=reset
typedef struct After { char c; short s; } After;
