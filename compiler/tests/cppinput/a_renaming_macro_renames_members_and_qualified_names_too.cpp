// cppinput: a macro that renames a name (OpenTTD's stdafx.h on macOS: `#define GetString OTTD_GetString`, as the SDK
// declares a GetString of its own) renames it wherever it is used, after `.`, `->` and `::` too, as the preprocessor
// does. Until 2026-12-05 the converter renamed it where it was declared and called bare only, so `widget->GetString()`
// and `::GetString(id)` named what no longer was ("has no member", "not declared").
#define GetString OTTD_GetString

int GetString(int id) { return id + 1; }

struct Widget
{
  int string = 4;

  int GetString() const { return this->string; }
};

struct Window
{
  Widget widget;

  int GetString(int id) const;
  int Caption() const { return ::GetString(this->widget.GetString()); }
};

int Window::GetString(int id) const { return ::GetString(id) * 10; }

int main()
{
  Window window;
  const Widget* widget = &window.widget;
  return window.Caption() == 5 && window.GetString(1) == 20 && widget->GetString() == 4 && GetString(2) == 3 ? 0 : 1;
}
