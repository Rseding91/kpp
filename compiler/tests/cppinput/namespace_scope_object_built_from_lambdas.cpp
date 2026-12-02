// cppinput: a namespace-scope object whose parenthesized arguments start with a lambda (Unreal's uLangCore, `const
// CAllocatorInstance GSystemAllocatorInstance([](const CAllocatorInstance *, size_t NumBytes) -> void * { ... }, ...)`):
// C++ reads an object, since no parameter starts with `[` but an attribute's `[[`, and so does the converter, which
// writes it with braces as any such object; a static member's definition too, and a lambda after a name as before
struct Funcs
{
  Funcs(int (*f)(int), int (*g)(int)) : f(f), g(g) {}
  int (*f)(int);
  int (*g)(int);
};

struct Holder
{
  static const Funcs table;
};

static int inc(int x)
{
  return x + 1;
}

const Funcs funcs([](int x) -> int { return x + 1; }, [](int x) { return x * 2; });
Funcs plain([](int x) { int doubled = x * 2; return doubled; }, inc);
const Funcs Holder::table([](int x) -> int { return x + 3; }, inc);
const Funcs mixed(inc, [](int x) { int tripled = x * 3; return tripled; });

int main()
{
  return funcs.f(1) + plain.f(2) + Holder::table.f(0) + mixed.g(1) == 2 + 4 + 3 + 3 ? 0 : 1;
}
