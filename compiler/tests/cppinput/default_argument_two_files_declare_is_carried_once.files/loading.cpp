// the other file of default_argument_two_files_declare_is_carried_once.cpp, which declares its Advance again with the
// same default
bool Advance(int& at, int limit, bool reverse = true);

int Load(int limit)
{
  int at = 0, steps = 0;
  while (Advance(at, limit, false))
    ++steps;
  return Advance(at, limit) ? -1 : steps;
}
