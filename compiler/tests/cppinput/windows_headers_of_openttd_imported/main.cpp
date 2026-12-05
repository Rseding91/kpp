// The Windows headers OpenTTD's Windows code includes are C imports, as windows.h is: WinHTTP's winhttp.h, Uniscribe's
// usp10.h, the multimedia timer's mmsystem.h, bcrypt.h (BCryptGenRandom), winnls.h, processthreadsapi.h and regstr.h.
// They were removed as headers the conversion did not know, which left their names undeclared (string_uniscribe.cpp's
// SCRIPT_ITEM, http_winhttp.cpp's WinHttpOpen, win32_main.cpp's timeBeginPeriod). (A case of a directory, so that its
// c-imports.kpp, where the imports are written, is compared and built with it; it runs on Windows alone.)
#include <windows.h>
#include <winhttp.h>
#include <usp10.h>
#include <mmsystem.h>
#include <bcrypt.h>
#include <winnls.h>
#include <processthreadsapi.h>
#include <regstr.h>

int main()
{
  if (sizeof(SCRIPT_ITEM) == 0 || WINHTTP_FLAG_SECURE != 0x00800000)
    return 1;
  if (TIMERR_NOERROR != 0 || BCRYPT_USE_SYSTEM_PREFERRED_RNG != 2 || LOCALE_NAME_MAX_LENGTH != 85)
    return 2;
  return GetCurrentProcessId() != 0 ? 0 : 3;
}
