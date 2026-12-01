// cppinput: a function whose declaration in a header gives a parameter the default `std::source_location::current()`
// and whose definition is in another file (OpenTTD's stdafx.h and error.cpp: `[[noreturn]] void NOT_REACHED(const
// std::source_location location = std::source_location::current());`): the declaration goes, and the default carried to
// the definition is kpp's caller location, `caller`, as where it is written (it was `std::CallerLocation::current()`,
// "std::CallerLocation has no member 'current'"; the header,
// source_location_default_of_a_declaration.files/report.h, is converted beside this file, and the two run together)
#include "report.h"

unsigned report(const char* what, const std::source_location location)
{
  return location.line() + (what[0] == 'x' ? 1000 : 0);
}

int main()
{
  unsigned first = report("a");
  unsigned second = report("x");
  return first > 0 && second - first == 1001 ? 0 : 1;
}
