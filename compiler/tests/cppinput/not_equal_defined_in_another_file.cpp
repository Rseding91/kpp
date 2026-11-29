// cppinput: a class's operator!= declared in its header beside its == and defined in another file as the negation of
// the == (Unreal's ConfigCacheIni.h and ConfigCacheIni.cpp: `return !(FConfigSection::operator==(Other));`) goes from
// both files, as kpp's `a != b` is `!(a == b)` (the header, not_equal_defined_in_another_file.files/section.h, is
// converted beside this file, and the two run together)
#include "section.h"

bool Section::operator==(const Section& other) const
{
  return count == other.count;
}

bool Section::operator!=(const Section& other) const
{
  return !(Section::operator==(other));
}

int main()
{
  Section a, b;
  b.count = 1;
  return a != b && !(a != a) ? 0 : 1;
}
