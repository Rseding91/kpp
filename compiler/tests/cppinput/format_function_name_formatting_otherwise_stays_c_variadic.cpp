// cppinput: the game's format functions, a C-variadic function named as one of them (log, logVerbose, make, printf, ...)
// whose last named parameter is `format`, take a Text, their calls the pieces: each formats through vssprintf (Factorio's
// CommonUtil). Unreal Navmesh's rcContext::log has such a name and shape and formats through FCStringAnsi::GetVarArgs: it
// stays C-variadic, its declaration in its header (format_function_name_formatting_otherwise_stays_c_variadic.files/
// context.h, converted beside this file) and its calls as written (until 2026-12-02 it took a Text, its body a todo:
// "'ap' is not declared")
#include <cstdarg>
#include <cstdio>
#include <string>
#include "context.h"

std::string vssprintf(const char* format, va_list args)
{
  char buffer[256];
  vsnprintf(buffer, sizeof(buffer), format, args);
  return buffer;
}

std::string last;

void logVerbose(const char* format, ...)
{
  va_list args;
  va_start(args, format);
  last = vssprintf(format, args);
  va_end(args);
}

void Context::log(int category, const char* format, ...)
{
  char message[64];
  va_list ap;
  va_start(ap, format);
  int length = vsnprintf(message, sizeof(message), format, ap);
  va_end(ap);
  total += category + length;
}

int main()
{
  logVerbose("%d apples", 3);
  Context context;
  context.log(1, "%s and %d", "pears", 12);
  return last == "3 apples" && context.total == 13 ? 0 : 1;
}
