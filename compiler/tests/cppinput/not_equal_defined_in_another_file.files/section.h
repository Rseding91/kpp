// the class of not_equal_defined_in_another_file.cpp, its operator!= declared beside its ==
#pragma once

struct Section
{
  int count = 0;
  bool operator==(const Section& other) const;
  bool operator!=(const Section& other) const;
};
