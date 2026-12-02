/* For interop/c_macro_with_a_character_literal.kpp: object-like macros whose body has a character literal, as winsock2.h's
   ioctl codes do once expanded (`#define FIONREAD _IOR('f',127,u_long)`, `#define _IOR(x,y,t)
   (IOC_OUT|(((long)sizeof(t)&IOCPARM_MASK)<<16)|((x)<<8)|(y))`), and one alone, in a sum, escaped and of four characters
   (wingdi.h's `#define LCS_SIGNATURE 'PSOC'`). */
typedef unsigned int my_ulong;
#define MY_IOCPARM_MASK 0x7f
#define MY_IOC_OUT 0x40000000
#define MY_IOC_IN 0x80000000
#define MY_IOR(x, y, t) (MY_IOC_OUT | (((long)sizeof(t) & MY_IOCPARM_MASK) << 16) | ((x) << 8) | (y))
#define MY_IOW(x, y, t) (MY_IOC_IN | (((long)sizeof(t) & MY_IOCPARM_MASK) << 16) | ((x) << 8) | (y))
#define MY_FIONREAD MY_IOR('f', 127, my_ulong)
#define MY_FIONBIO MY_IOW('f', 126, my_ulong)
#define MY_LETTER 'A'
#define MY_NEXT_LINE ('\n' + 1)
#define MY_QUOTE '\''
#define MY_SIGNATURE 'PSOC'
