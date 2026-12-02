#include <memory>
#include <string>

bool Load(const std::string &name, std::shared_ptr<int> filter = nullptr)
{
	return !name.empty() && filter == nullptr;
}

int LoadedLength(const std::string &name)
{
	return Load(name) ? (int)name.size() : 0;
}
