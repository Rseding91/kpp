// cppinput: a global used in a namespace whose name is the global's with one letter before it (Unreal Core's
// OodleDataCompression.cpp: its log category OodleDataCompression in namespace FOodleDataCompression). The converter
// asks of a name in a class or namespace whether it is that scope's own name
// (out_of_line_definitions_after_a_removed_using_directive); here the scope's name is one letter longer than the
// name, and the check must not look before the scope's name.

struct FLogCategory
{
	int Verbosity = 2;
	bool IsSuppressed(int Level) const { return Level > Verbosity; }
};

FLogCategory Oodle;

namespace FOodle
{
int Decode(int Level)
{
	return Oodle.IsSuppressed(Level) ? 0 : Level;
}
}

int main()
{
	return FOodle::Decode(1) == 1 && FOodle::Decode(3) == 0 ? 0 : 1;
}
