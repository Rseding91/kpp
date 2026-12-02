// cppinput: C casts one after another, each to a type named by an identifier, of a parenthesized expression followed by
// `->`, `.`, `[`, `(` or `++`: C++ casts the whole postfix expression, as after one cast (cast_of_a_postfix_expression):
// `(Wide)(Word)(p)->value` is `(Wide)((Word)((p)->value))`, written `(Wide)(Word)((p)->value)`, where kpp refuses the
// casts followed by `->` (until 2026-12-02 it read them as the member of the casts, `((Wide)(Word)(p))->value`)
typedef unsigned long long Wide;
using Word = unsigned int;
using Count = int;
typedef unsigned char Byte;

struct Holder
{
  Wide value = 3;
};

struct Box
{
  Box(int k) : kind(k + 100) {}

  int kind = 0;
};

struct Item
{
  operator int() const { return 7; }

  int kind = 5;
};

int twice(int v)
{
  return v * 2;
}

int main()
{
  Item item;
  Holder holder;
  Holder* p = &holder;
  Wide values[] = {10, 20};
  Wide* q = values;
  int count = 5;
  Wide data = 0x00000003FFFFFF07ull;
  Box box = (Box)(Count)(item).kind;
  Wide wide = (Wide)(Word)(p)->value;
  Wide second = (Wide)(Word)(q)[1];
  Box doubled = (Box)(Count)(twice)(4);
  Box up = (Box)(Count)(count)++;
  Wide three = (Wide)(Word)(Count)(holder).value;
  // (no postfix: casts of the parenthesized expression, three of them too)
  Wide bytes = (Wide)(Word)(Byte)(data);
  Box plain = (Box)(Count)(item);
  return box.kind == 105 && wide == 3 && second == 20 && doubled.kind == 108 && up.kind == 105 && count == 6 && three == 3 &&
         bytes == 7 && plain.kind == 107 ? 0 : 1;
}
