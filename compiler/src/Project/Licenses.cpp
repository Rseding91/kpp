// licenses.txt (library-registry.md, "Licensing": "every build writes build/<configuration>/licenses.txt: the license
// texts of every library in the program with a notice requirement"): beside a configuration's programs, the licence
// files of the kpp libraries they use whose licences ask a program built from them to carry their notices, and the
// names of those that ask nothing of it.
#include "Project/Internal.hpp"
#include <cctype>

namespace projects
{
  namespace
  {
    std::string lower(std::string text)
    {
      for (char& c : text)
        c = char(tolower((unsigned char)c));
      return text;
    }

    // An SPDX licence expression (OR below AND below WITH, and parentheses), read for one thing: whether a program
    // compiled from code under it may leave out every notice. An OR may when one of its sides may (the user chooses
    // that one), an AND when both may. A licence may when it asks nothing of object code: zlib's and libpng's ask for
    // their notices in source distributions only, the Boost licence exempts machine-executable object code, the rest
    // give the code away, and Apache-2.0 WITH LLVM-exception (kpp's own) waives sections 4(a), 4(b) and 4(d) for it.
    // Anything else, or an expression this does not read, asks for the notices.
    class Expression
    {
    public:
      explicit Expression(const std::string& text)
      {
        for (size_t i = 0; i < text.size();)
        {
          char c = text[i];
          if (isspace((unsigned char)c))
            ++i;
          else if (c == '(' || c == ')')
            this->tokens.push_back(std::string(1, c)), ++i;
          else
          {
            size_t end = i;
            while (end < text.size() && !isspace((unsigned char)text[end]) && text[end] != '(' && text[end] != ')')
              ++end;
            this->tokens.push_back(text.substr(i, end - i));
            i = end;
          }
        }
      }

      bool asksNothing()
      {
        bool value = !this->tokens.empty() && this->any();
        return value && this->read && this->at == this->tokens.size();
      }

    private:
      bool any()
      {
        bool value = this->all();
        while (this->next("OR"))
        {
          bool right = this->all();
          value = value || right;
        }
        return value;
      }

      bool all()
      {
        bool value = this->one();
        while (this->next("AND"))
        {
          bool right = this->one();
          value = value && right;
        }
        return value;
      }

      bool one()
      {
        if (this->next("("))
        {
          bool value = this->any();
          this->read = this->next(")") && this->read;
          return value;
        }
        if (this->at == this->tokens.size() || this->operatorAt())
        {
          this->read = false;
          return false;
        }
        std::string id = lower(this->tokens[this->at++]); // (identifiers in any letter case, the operators not)
        if (!this->next("WITH"))
          return freeOfNotices(id);
        if (this->at == this->tokens.size() || this->operatorAt())
        {
          this->read = false;
          return false;
        }
        std::string exception = lower(this->tokens[this->at++]);
        return (id == "apache-2.0" && exception == "llvm-exception") || freeOfNotices(id);
      }

      static bool freeOfNotices(const std::string& id)
      {
        for (const char* name : {"zlib", "libpng-2.0", "libpng", "bsl-1.0", "unlicense", "cc0-1.0", "0bsd", "mit-0"})
          if (id == name)
            return true;
        return false;
      }

      bool operatorAt() const
      {
        const std::string& t = this->tokens[this->at];
        return t == "AND" || t == "OR" || t == "WITH" || t == "(" || t == ")";
      }

      bool next(const char* token)
      {
        if (this->at == this->tokens.size() || this->tokens[this->at] != token)
          return false;
        ++this->at;
        return true;
      }

      std::vector<std::string> tokens;
      size_t at = 0;
      bool read = true;
    };

    // A library's licence files, by their paths in its directory: the files at its top whose names start with LICENSE,
    // LICENCE, COPYING or NOTICE (in any letter case), and those of a LICENSES directory there (REUSE's).
    std::vector<std::pair<std::string, fs::path>> licenceFiles(const fs::path& directory)
    {
      std::vector<std::pair<std::string, fs::path>> out;
      std::error_code ec;
      for (fs::directory_iterator it(directory, ec), end; !ec && it != end; it.increment(ec))
      {
        std::string name = utf8Path(it->path().filename()), low = lower(name);
        std::error_code ignored;
        if (it->is_directory(ignored) && low == "licenses")
        {
          for (fs::recursive_directory_iterator inner(it->path(), ignored), last; !ignored && inner != last; inner.increment(ignored))
            if (inner->is_regular_file(ignored))
              out.push_back({utf8Path(inner->path().lexically_relative(directory)), inner->path()});
          continue;
        }
        if (!it->is_regular_file(ignored))
          continue;
        for (const char* start : {"license", "licence", "copying", "notice"})
          if (low.rfind(start, 0) == 0)
          {
            out.push_back({name, it->path()});
            break;
          }
      }
      std::sort(out.begin(), out.end());
      return out;
    }
  }

  bool asksNoNotice(const std::string& expression) { return Expression(expression).asksNothing(); }

  bool writeLicenses(const fs::path& root, const Description& d, const Program& built, const Request& request)
  {
    // The kpp libraries of every program of the configuration (those of the library's own tests' program too), by name.
    std::map<std::string, const ProjectLibrary*> libraries;
    for (const ProjectLibrary& l : built.kppLibraries)
      libraries.emplace(l.name, &l);
    for (const Program& p : d.programs)
      if (p.configuration == built.configuration)
        for (const ProjectLibrary& l : p.kppLibraries)
          libraries.emplace(l.name, &l);
    fs::path file = exeOf(root, built, request).parent_path() / "licenses.txt";
    std::error_code ec;
    if (libraries.empty())
    {
      fs::remove(file, ec); // (one an earlier build wrote, when the programs used libraries)
      return true;
    }
    auto shown = [](const ProjectLibrary& l)
    {
      std::string text = l.name + (l.version.empty() ? "" : " " + l.version) + " (";
      return text + (l.license.empty() ? std::string("its build.kpp declares no licence") : l.license) + ")";
    };
    std::string text = "The licence texts the programs in build/" + built.configuration + " carry: those of the kpp libraries they use whose "
                       "licences ask a program\nbuilt from them to carry their notices. Ship this file with the programs. kpp writes it at "
                       "each build, from the\nlibraries' licence files (kpp's docs/build.md, \"licenses.txt\").\n";
    std::string withoutNotices;
    size_t carried = 0;
    const std::string rule(100, '=');
    for (const auto& [name, l] : libraries)
    {
      if (!l->license.empty() && asksNoNotice(l->license))
      {
        withoutNotices += (withoutNotices.empty() ? "" : ", ") + shown(*l);
        continue;
      }
      ++carried;
      text += "\n" + rule + "\n" + shown(*l) + "\n" + rule + "\n";
      std::vector<std::pair<std::string, fs::path>> files = licenceFiles(l->directory);
      if (files.empty())
        text += "\nNo licence file in its directory (LICENSE, LICENCE, COPYING or NOTICE at its top, or a LICENSES directory): ask its\n"
                "authors which notices a program built from it carries.\n";
      for (const auto& [path, full] : files)
      {
        std::string content;
        if (!readBytes(full, content))
        {
          fprintf(stderr, "error: kpp cannot read %s for %s\n", full.string().c_str(), file.string().c_str());
          return false;
        }
        if (!content.empty() && content.back() != '\n')
          content += '\n';
        text += "\n" + path + ":\n\n" + content;
      }
    }
    if (!carried)
      text += "\nNo library here asks for its notices in a program built from it.\n";
    if (!withoutNotices.empty())
      text += "\nThese ask nothing of a program built from them, so their texts are not here: " + withoutNotices + ".\n";
    if (readText(file) == text)
      return true;
    std::string error;
    if (writeBytes(file, text, error))
      return true;
    fprintf(stderr, "error: %s\n", error.c_str());
    return false;
  }
}
