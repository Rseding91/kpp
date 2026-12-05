// cppinput: macOS's (--convert-platform mac) C header macros are its own, not glibc's or FreeBSD's: sys/select.h's
// FD_SET, FD_CLR and FD_ISSET call the SDK's inline functions (`__darwin_fd_set((fd), (set))`; its set is an array of
// __int32_t, with no __fd_mask), sys/_endian.h's htons, ntohs, htonl and ntohl are libkern's swaps (macros alone: no
// function of their names is declared), and sys/stat.h's st_mtime is st_mtimespec.tv_sec, where its sigaction's
// sa_handler is FreeBSD's. OpenTTD's network code converted for macOS as FreeBSD: 13 "'__fd_mask' is not declared", and
// htons, ntohs and htonl not declared. darwin.h here stands for the SDK's headers, which a converted program would import,
// as cppinput runs on Windows too.
#include "darwin.h"

static int handled = 0;
static void onSignal(int signal) { handled = signal; }

int main()
{
	fd_set set;
	FD_ZERO(&set);
	FD_SET(3, &set);
	FD_SET(70, &set);
	int failures = 0;
	if (!FD_ISSET(3, &set) || !FD_ISSET(70, &set) || FD_ISSET(4, &set) || FD_ISSET(6, &set)) ++failures;
	// descriptor 70 is bit 6 of word 2 of macOS's 32-bit words
	if (set.fds_bits[0] != 8 || set.fds_bits[2] != 64) ++failures;
	FD_CLR(3, &set);
	if (FD_ISSET(3, &set) || !FD_ISSET(70, &set) || set.fds_bits[0] != 0) ++failures;
	FD_SET(5000, &set); // (past the set's size: the SDK's check leaves the set as it was)
	if (set.fds_bits[2] != 64) ++failures;
	unsigned short port = 0x1234;
	unsigned int address = 0x0a000001;
	unsigned short networkPort = htons(port);
	unsigned int networkAddress = htonl(address);
	if (networkPort != 0x3412 || ntohs(networkPort) != port || networkAddress != 0x0100000a || ntohl(networkAddress) != address) ++failures;
	struct signal_action action;
	action.sa_handler = onSignal;
	action.sa_handler(13);
	if (handled != 13) ++failures;
	struct file_status status;
	status.st_mtime = 1700000000;
	if (status.st_mtimespec.tv_sec != 1700000000) ++failures;
	return failures;
}
