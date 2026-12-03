// A project's copies of registry releases (docs/build.md, "build.lock and the copies"; kovarex, 2026-12-03: "people
// might want to change the libraries when they need to, and it shouldn't be a problem"): kpp vendor copies the
// release build.lock names into libraries/NAME and records the copy in build.lock, and kpp diff shows a copy's
// changes against the release it came from, as a patch for the library's maintainers.
#include "Project/Internal.hpp"
#include <thread>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace projects
{
  namespace
  {
    // The names and --registry DIR (relative to the directory kpp started in) of kpp vendor's and kpp diff's command
    // line; false, the error printed, for anything else.
    bool copyArguments(const char* command, const fs::path& from, int argc, char** argv, std::vector<std::string>& names,
                       Request& request)
    {
      for (int i = 2; i < argc; ++i)
      {
        std::string arg = argv[i];
        if (arg == "--registry")
        {
          if (i + 1 >= argc)
          {
            fprintf(stderr, "error: --registry needs the directory of a store (kpp publish --store writes one)\n");
            return false;
          }
          request.registry = (from / argv[++i]).lexically_normal().string();
        }
        else if (arg.empty() || arg[0] == '-')
        {
          fprintf(stderr, "error: kpp %s takes the names of registry libraries and --registry DIR, not %s (docs/build.md, "
                          "\"build.lock and the copies\")\n", command, arg.c_str());
          return false;
        }
        else
          names.push_back(arg);
      }
      return true;
    }

    // build.lock's lines; none when there is no build.lock. False, the error printed, when it is not build.lock's form.
    bool lockLines(const fs::path& file, std::vector<Locked>& lines)
    {
      std::error_code ec;
      std::string error;
      if (!fs::exists(file, ec) || readLock(file, lines, error))
        return true;
      fprintf(stderr, "%s\n", error.c_str());
      return false;
    }

    // A release's files from kpp's cache, checked against its tree hash (the cache is read-only, but a person can
    // still change it).
    bool releaseFiles(const Locked& release, const fs::path& directory, std::vector<ReleaseFile>& files)
    {
      std::string error;
      if (!filesOf(directory, files, error))
      {
        fprintf(stderr, "error: %s\n", error.c_str());
        return false;
      }
      if (treeHashOf(manifestOf(files)) == release.tree)
        return true;
      fprintf(stderr, "error: kpp's cache of releases has %s, whose files are not %s (%s): delete it, and kpp unpacks the release again\n",
              directory.string().c_str(), release.shown().c_str(), release.tree.c_str());
      return false;
    }

    // A directory written beside its place and moved there whole (Windows refuses the move while a virus scanner reads a
    // file just written in it: tried again for 5 s).
    bool moveInto(const fs::path& partial, const fs::path& directory, std::string& error)
    {
      std::error_code ec;
      for (int attempt = 0; attempt < 100; ++attempt)
      {
        fs::rename(partial, directory, ec);
        if (!ec)
          return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
      }
      error = "cannot move " + partial.string() + " to " + directory.string() + ": " + ec.message();
      return false;
    }
  }

  int vendorLibraries(const fs::path& root, const fs::path& from, int argc, char** argv)
  {
    Request request;
    request.server = false;
    request.writeLock = true;
    std::vector<std::string> names;
    if (!copyArguments("vendor", from, argc, argv, names, request))
      return 2;
    // build.lock as a build has it first: the releases the project's use() lines choose now.
    Description d;
    if (!describe(root, request, d) || !resolveUses(root, request, d))
      return 1;
    fs::path file = root / "build.lock";
    std::vector<Locked> lines;
    if (!lockLines(file, lines))
      return 1;
    std::vector<size_t> copied; // indexes into lines
    std::error_code ec;
    for (size_t i = 0; i < lines.size() && names.empty(); ++i)
      if (lines[i].copy.empty())
        copied.push_back(i);
    if (names.empty() && copied.empty())
    {
      printf(lines.empty() ? "kpp: the project uses no registry library, so there is nothing to copy\n"
                           : "kpp: the project keeps a copy of every registry library it uses already\n");
      return 0;
    }
    for (const std::string& name : names)
    {
      auto l = std::find_if(lines.begin(), lines.end(), [&](const Locked& x) { return x.name == name; });
      if (l == lines.end())
      {
        if (fs::is_regular_file(root / "libraries" / name / "build.kpp", ec))
          fprintf(stderr, "error: libraries/%s is the project's own library, not a copy of a release: build.lock has no line for it\n", name.c_str());
        else
          fprintf(stderr, "error: the project uses no registry library %s (build.lock has no line for it): kpp vendor copies the releases "
                          "build.lock names\n", name.c_str());
        return 1;
      }
      if (!l->copy.empty())
        printf("kpp: the project keeps %s in %s already\n", l->shown().c_str(), l->copy.c_str());
      else if (std::find(copied.begin(), copied.end(), size_t(l - lines.begin())) == copied.end())
        copied.push_back(size_t(l - lines.begin()));
    }
    Registry registry(root, request);
    if (!registry.load())
      return 1;
    for (size_t i : copied)
    {
      Locked& l = lines[i];
      fs::path there = root / "libraries" / l.name, release;
      std::vector<ReleaseFile> files;
      if (!registry.obtain(l, file.string(), there, release) || !releaseFiles(l, release, files))
        return 1;
      // (an empty directory left by hand is taken; anything else in the way is the project's to move)
      if (fs::exists(there, ec) && (!fs::is_directory(there, ec) || !fs::is_empty(there, ec) || !fs::remove(there, ec)))
      {
        fprintf(stderr, "error: %s is there already: move it away, and kpp vendor copies %s there\n", there.string().c_str(), l.shown().c_str());
        return 1;
      }
      fs::path partial = root / "libraries" / ("." + l.name + ".partial-" + std::to_string(host::processId()));
      std::string error;
      fs::remove_all(partial, ec);
      if (!writeFiles(partial, files, false, error) || !moveInto(partial, there, error))
      {
        fprintf(stderr, "error: %s\n", error.c_str());
        fs::remove_all(partial, ec);
        return 1;
      }
      // build.lock written after each copy, so that it records every copy there is.
      l.copy = "libraries/" + l.name;
      if (!writeBytes(file, lockText(lines), error))
      {
        fprintf(stderr, "error: %s\n", error.c_str());
        return 1;
      }
      printf("kpp: copied %s into libraries/%s (%zu files), and build.lock records the copy\n", l.shown().c_str(), l.name.c_str(), files.size());
    }
    return 0;
  }

  int diffLibraries(const fs::path& root, const fs::path& from, int argc, char** argv)
  {
    Request request;
    request.server = false;
    std::vector<std::string> names;
    if (!copyArguments("diff", from, argc, argv, names, request))
      return 2;
    if (names.size() != 1)
    {
      fprintf(stderr, "error: kpp diff NAME shows the changes of the project's copy libraries/NAME against the release it came from\n");
      return 2;
    }
    const std::string& name = names[0];
    fs::path file = root / "build.lock";
    std::vector<Locked> lines;
    if (!lockLines(file, lines))
      return 1;
    auto l = std::find_if(lines.begin(), lines.end(), [&](const Locked& x) { return x.name == name; });
    std::error_code ec;
    if (l == lines.end())
    {
      fprintf(stderr, "error: build.lock has no line for %s: kpp diff shows the changes of a copy of a registry library against its release, "
                      "and the project keeps none of %s\n", name.c_str(), name.c_str());
      return 1;
    }
    if (l->copy.empty())
    {
      fprintf(stderr, "error: the project takes %s from the registry as it is, and keeps no copy of it (kpp vendor %s makes one)\n",
              l->shown().c_str(), name.c_str());
      return 1;
    }
    fs::path there = root / host::pathOfUtf8(l->copy), release;
    if (!fs::is_directory(there, ec))
    {
      fprintf(stderr, "error: %s, the copy of %s that build.lock records, is not there\n", there.string().c_str(), l->shown().c_str());
      return 1;
    }
    Registry registry(root, request);
    std::vector<ReleaseFile> before, after, unfiltered;
    std::string error;
    if (!registry.load() || !registry.obtain(*l, file.string(), there, release) || !releaseFiles(*l, release, unfiltered))
      return 1;
    if (!filesOf(there, after, error, copyLeaves))
    {
      fprintf(stderr, "error: %s\n", error.c_str());
      return 1;
    }
    // What a copy leaves out of the library is left out of the release too (a release written by hand may have it).
    for (ReleaseFile& f : unfiltered)
      if (!copyLeaves(f.path))
        before.push_back(std::move(f));
    std::string text;
    for (size_t i = 0, j = 0; i < before.size() || j < after.size();)
    {
      if (j == after.size() || (i < before.size() && before[i].path < after[j].path))
      {
        text += unifiedDiff(before[i].path, &before[i].content, nullptr);
        ++i;
      }
      else if (i == before.size() || after[j].path < before[i].path)
      {
        text += unifiedDiff(after[j].path, nullptr, &after[j].content);
        ++j;
      }
      else
      {
        text += unifiedDiff(after[j].path, &before[i].content, &after[j].content);
        ++i, ++j;
      }
    }
    if (text.empty())
    {
      fprintf(stderr, "kpp: %s is %s as released\n", l->copy.c_str(), l->shown().c_str());
      return 0;
    }
#ifdef _WIN32
    fflush(stdout);
    _setmode(_fileno(stdout), _O_BINARY); // (the patch's own line ends, never CRLF for LF)
#endif
    fwrite(text.data(), 1, text.size(), stdout);
    return 0;
  }
}
