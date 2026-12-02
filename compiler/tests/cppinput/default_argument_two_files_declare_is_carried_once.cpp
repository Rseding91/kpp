// cppinput: a function's default argument that declarations in two files give alike is carried to its definition
// once: OpenTTD's TrainController, declared with `bool reverse = true` in train_cmd.cpp, where it is defined, and
// again in saveload/vehicle_sl.cpp, was `bool reverse = true = true` (the other file,
// default_argument_two_files_declare_is_carried_once.files/loading.cpp, is converted beside this file, and the two
// run together)
bool Advance(int& at, int limit, bool reverse = true);

int Count(int limit)
{
  int at = 0, steps = 0;
  while (Advance(at, limit))
    ++steps;
  return steps;
}

bool Advance(int& at, int limit, bool reverse)
{
  if (at >= limit)
    return false;
  at += reverse ? 1 : 2;
  return true;
}

int Load(int limit);

int main()
{
  return Count(4) == 4 && Load(4) == 2 ? 0 : 1;
}
