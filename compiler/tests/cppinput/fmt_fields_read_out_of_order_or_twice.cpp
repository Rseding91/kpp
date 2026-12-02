// cppinput: a {fmt} call whose fields read their arguments out of order, or one of them twice, is the pieces in the
// fields' order, in code as in a macro's expansion: OpenTTD's `fmt::format("{1}{0}{1}", method_name, suspendable ? "@" :
// "")` (squirrel.cpp) and the dummy script's text, which reads `{0}` nine times (script_info_dummy.cpp). An argument read
// twice is one whose text may be (a name, a member, a literal, a cast, a condition choosing between them), and every
// argument is evaluated once, as C++ evaluates it, in an order it leaves unspecified. Until 2026-12-02 such a call in
// code stayed as it is (counted), an error in kpp.
#include <string>

template <class... Args>
void format_append(std::string &out, fmt::format_string<Args...> &&fmt, Args&&... args)
{
	fmt::format_to(std::back_inserter(out), std::forward<decltype(fmt)>(fmt), std::forward<decltype(args)>(args)...);
}

#define TWICE(statement) do { statement; statement; } while (false)

int calls = 0;

int Next() { return ++calls; }

int main()
{
	std::string method_name = "Sleep";
	bool suspendable = true;
	std::string_view type = "AI";
	int failures = 0;
	if (fmt::format("{1}{0}{1}", method_name, suspendable ? "@" : "") != "@Sleep@") ++failures;
	std::string script = fmt::format(
			"class Dummy{0} extends {0}Info {{\n"
			"function GetName() {{ return \"Dummy{0}\"; }}\n"
			"}} /* {1}/ */\n", type, "ai");
	if (script != "class DummyAI extends AIInfo {\nfunction GetName() { return \"DummyAI\"; }\n} /* ai/ */\n") ++failures;
	std::string controller;
	format_append(controller, "{0}Controller {1} {0}", type, method_name.size());
	if (controller != "AIController 5 AI") ++failures;
	if (fmt::format("{1}:{0}", Next(), method_name) != "Sleep:1" || calls != 1) ++failures;
	std::string twice;
	TWICE(format_append(twice, "{1}{0}", "b", type));
	if (twice != "AIbAIb") ++failures;
	return failures;
}
