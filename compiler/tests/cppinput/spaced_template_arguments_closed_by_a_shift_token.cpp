// cppinput: a class template's or an alias template's name before a spaced `<` (Unreal's AnalyticsProviderCSV.h:
// `using TArchives = TMap < FString, TSharedPtr<FArchive>>;`): C++ reads its template arguments however the `<` is
// spaced, so the last one, closed by `>>`, stays as written; a comparison of values before a shift is still written
// in parentheses
template <typename K, typename V>
struct TMap
{
  K key;
  V value;
};

template <typename T>
struct TSharedPtr
{
  T* pointer = nullptr;
};

template <typename T, typename U>
using TPair = TMap<T, U>;

struct FArchive
{
  int size = 0;
};

using TArchives = TMap < int, TSharedPtr<FArchive>>;
using TCounts = TPair < int, TSharedPtr<int>>;

int pick(bool first, int second, int third)
{
  return first ? second + third : 0;
}

int main()
{
  FArchive archive;
  archive.size = 3;
  TArchives archives;
  archives.key = 1;
  archives.value.pointer = &archive;
  TCounts counts;
  counts.key = 2;
  int limit = 8, size = 64;
  return pick(archives.key < limit, archives.value.pointer->size + counts.key, size >> 4) == 9 ? 0 : 1;
}
