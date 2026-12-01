// cppinput: off Windows (--convert-platform linux) sys/select.h's FD_ZERO, FD_SET, FD_CLR and FD_ISSET are a set's bits,
// as glibc's bits/select.h writes them (an array of __fd_mask, bit fd % its width of word fd / its width), not Windows'
// count and array of sockets (`kppFdSet((SOCKET)(fd), set)`, `__WSAFDIsSet`), which OpenTTD's POSIX network code took on
// Linux. select.h here stands for glibc's x86-64 sys/select.h, which a converted program would import, as cppinput runs
// on Windows too.
#include "select.h"

int main()
{
	fd_set set;
	FD_ZERO(&set);
	FD_SET(3, &set);
	FD_SET(70, &set);
	int failures = 0;
	if (!FD_ISSET(3, &set) || !FD_ISSET(70, &set) || FD_ISSET(4, &set) || FD_ISSET(6, &set)) ++failures;
	if (set.fds_bits[0] != 8 || set.fds_bits[1] != 64) ++failures;
	FD_CLR(3, &set);
	if (FD_ISSET(3, &set) || !FD_ISSET(70, &set) || set.fds_bits[0] != 0) ++failures;
	FD_ZERO(&set);
	if (FD_ISSET(70, &set) || set.fds_bits[1] != 0) ++failures;
	return failures;
}
