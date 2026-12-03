// kpp publish (docs/build.md, "Publishing a library"; library-registry.md, "The libraries the game uses, on
// kpp.net"): a library's release, its files hashed as the registry hashes a tree (kppnet/registry/tree_hash.py is
// the reference, which this agrees with byte for byte), packed, signed with the maintainer's SSH key, and written
// into a store in a directory (kppnet/registry/layout.md) with its index entry and a line of the store's log.
// kpp.net's own publishing (registry.cgi) is not built yet: --store DIR is the only place a release goes.
#include "Project/Internal.hpp"
#include "sha256.hpp"
#include <cctype>
#include <functional>
#include <ctime>
#include <set>
#include <type_traits>

namespace projects
{
  namespace
  {
#include "Lsp/Json.hpp"
#include "Lsp/JsonParser.hpp"

    // One file of a release: its path in it ('/' between parts, UTF-8) and where it is.
    struct ReleaseFile
    {
      std::string path;
      fs::path full;
      std::string content;
    };

    std::string utf8(const fs::path& path)
    {
      std::u8string text = path.generic_u8string();
      return std::string(text.begin(), text.end());
    }

    std::string lower(std::string text)
    {
      for (char& c : text)
        c = char(tolower((unsigned char)c));
      return text;
    }

    bool readBytes(const fs::path& path, std::string& out)
    {
      FILE* file = host::openFile(path, "rb");
      if (!file)
        return false;
      char buffer[1 << 16];
      for (size_t n; (n = fread(buffer, 1, sizeof buffer, file)) > 0;)
        out.append(buffer, n);
      bool ok = !ferror(file);
      fclose(file);
      return ok;
    }

    // bytes into path, through path.partial and a rename, so that a reader sees the old file or the new one.
    bool writeBytes(const fs::path& path, const std::string& bytes, std::string& error)
    {
      std::error_code ec;
      fs::create_directories(path.parent_path(), ec);
      fs::path partial = path;
      partial += ".partial";
      FILE* file = host::openFile(partial, "wb");
      if (!file)
      {
        error = "cannot write " + partial.string() + ": " + strerror(errno);
        return false;
      }
      bool written = fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
      written = fclose(file) == 0 && written;
      if (written)
        fs::rename(partial, path, ec);
      if (!written || ec)
      {
        error = "cannot write " + path.string() + (ec ? ": " + ec.message() : std::string());
        fs::remove(partial, ec);
        return false;
      }
      return true;
    }

    // A readme's or a licence's name at a library's top, which every release holds: README, LICENSE, LICENCE,
    // COPYING, NOTICE, AUTHORS or CHANGELOG, with any ending (LICENSE.txt, README.md), in any letter case.
    bool topDocument(const std::string& name)
    {
      std::string n = lower(name);
      for (const char* start : {"readme", "license", "licence", "copying", "notice", "authors", "changelog"})
        if (n.rfind(start, 0) == 0)
          return true;
      return false;
    }

    bool licenceText(const std::string& name)
    {
      std::string n = lower(name);
      return n.rfind("license", 0) == 0 || n.rfind("licence", 0) == 0 || n.rfind("copying", 0) == 0;
    }

    // A prebuilt binary, which a release does not hold (library-registry.md, "C dependencies": a binary
    // library is a kind of its own, not built yet): an executable, a shared or static library, an object, a
    // debugger's database.
    bool prebuilt(const std::string& path)
    {
      std::string n = lower(path.substr(path.rfind('/') + 1));
      for (const char* ending : {".exe", ".dll", ".so", ".dylib", ".lib", ".a", ".o", ".obj", ".pdb", ".ilk", ".exp"})
        if (n.size() > strlen(ending) && n.compare(n.size() - strlen(ending), std::string::npos, ending) == 0)
          return true;
      return n.find(".so.") != std::string::npos;
    }

    // What a release holds (docs/build.md, "Publishing a library"): build.kpp, the library's roots, the
    // paths release() names, and the readme and licence files at its top. Left out, anywhere under them:
    // a file or directory whose name starts with a dot (.git), and the test roots unless release() names
    // them; at the top, build/, libraries/ (the libraries it uses, which are releases of their own) and
    // build.kpp.user. A symbolic link or another file that is not a regular one is an error (tree_hash.py's
    // rule), as are two paths that differ only in letter case (the release must unpack on Windows).
    class ReleaseFiles
    {
    public:
      ReleaseFiles(const fs::path& base, const KppLibrary& library) : base(fs::absolute(base).lexically_normal())
      {
        for (const std::string& t : library.testRoots)
          this->testRoots.push_back(utf8(host::pathOfUtf8(t).lexically_normal()));
        for (const std::string& r : library.releasePaths)
          this->named.push_back(utf8(host::pathOfUtf8(r).lexically_normal()));
      }

      bool add(const std::string& relative, const char* what, std::string& error)
      {
        fs::path start = (base / host::pathOfUtf8(relative)).lexically_normal();
        std::error_code ec;
        if (!isInside(base, start) && start != base)
        {
          error = std::string(what) + " " + relative + " is outside the library's directory " + base.string();
          return false;
        }
        fs::file_status status = fs::symlink_status(start, ec);
        if (ec || !fs::exists(status))
        {
          error = std::string(what) + " " + relative + " is not there (" + start.string() + ")";
          return false;
        }
        if (fs::is_regular_file(status))
          return file(start, error);
        if (!fs::is_directory(status))
          return special(start, error);
        if (start != base && left(utf8(start.lexically_relative(base))))
        {
          error = std::string(what) + " " + relative + " is left out of every release: a name that starts with a dot, build/, libraries/, "
                  "build.kpp.user or a test root";
          return false;
        }
        fs::recursive_directory_iterator it(start, fs::directory_options::none, ec), end;
        for (; !ec && it != end; it.increment(ec))
        {
          const fs::directory_entry& entry = *it;
          std::string path = utf8(entry.path().lexically_relative(base));
          fs::file_status s = entry.symlink_status(ec);
          if (ec)
            break;
          if (left(path))
          {
            if (fs::is_directory(s))
              it.disable_recursion_pending();
            continue;
          }
          if (fs::is_directory(s))
            continue;
          if (!fs::is_regular_file(s))
            return special(entry.path(), error);
          if (!file(entry.path(), error))
            return false;
        }
        if (ec)
        {
          error = "cannot list " + start.string() + ": " + ec.message();
          return false;
        }
        return true;
      }

      // The files, sorted by the bytes of their paths, each read; false for two paths that differ only in
      // letter case.
      bool finish(std::vector<ReleaseFile>& out, std::string& error)
      {
        std::map<std::string, std::string> seen;
        for (const auto& [path, full] : this->files)
        {
          auto [at, added] = seen.emplace(lower(path), path);
          if (!added)
          {
            error = at->second + " and " + path + " differ only in letter case, and a release must unpack on Windows";
            return false;
          }
          ReleaseFile& f = out.emplace_back(ReleaseFile{path, full, {}});
          if (!readBytes(full, f.content))
          {
            error = "cannot read " + full.string();
            return false;
          }
        }
        return true;
      }

    private:
      static bool under(const std::string& path, const std::string& directory)
      {
        return path == directory || (path.size() > directory.size() && path.compare(0, directory.size(), directory) == 0 &&
                                      path[directory.size()] == '/');
      }

      // Whether the release leaves path out (relative to the library's directory).
      bool left(const std::string& path) const
      {
        for (size_t at = 0; at < path.size();)
        {
          size_t slash = std::min(path.find('/', at), path.size());
          if (path[at] == '.')
            return true;
          at = slash + 1;
        }
        std::string top = path.substr(0, path.find('/'));
        if (top == "build" || top == "libraries" || path == "build.kpp.user")
          return true;
        for (const std::string& t : this->testRoots)
          if (under(path, t) && std::none_of(this->named.begin(), this->named.end(), [&](const std::string& n) { return under(path, n); }))
            return true;
        return false;
      }

      bool file(const fs::path& full, std::string& error)
      {
        std::string path = utf8(full.lexically_relative(base));
        if (prebuilt(path))
        {
          error = path + " is a prebuilt binary, which a release does not hold: it is source (library-registry.md, \"C dependencies\")";
          return false;
        }
        this->files.emplace(path, full);
        return true;
      }

      static bool special(const fs::path& full, std::string& error)
      {
        error = full.string() + " is a symbolic link or another file that is not a regular one, which a release cannot hold";
        return false;
      }

      fs::path base;
      std::vector<std::string> testRoots, named;
      std::map<std::string, fs::path> files; // by path: sorted by its bytes
    };

    // The registry's manifest of a release's files (tree_hash.py's): a line per file, `<sha256 of its
    // content> <size> <path>\n`, the content as stored; the tree hash is the SHA-256 of the manifest.
    std::string manifestOf(const std::vector<ReleaseFile>& files)
    {
      std::string manifest;
      for (const ReleaseFile& f : files)
        manifest += Sha256::of(f.content) + " " + std::to_string(f.content.size()) + " " + f.path + "\n";
      return manifest;
    }

    uint32_t crc32(std::string_view data)
    {
      static uint32_t table[256];
      static bool made = false;
      if (!made)
      {
        for (uint32_t n = 0; n < 256; ++n)
        {
          uint32_t c = n;
          for (int k = 0; k < 8; ++k)
            c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
          table[n] = c;
        }
        made = true;
      }
      uint32_t c = 0xFFFFFFFFu;
      for (unsigned char byte : data)
        c = table[(c ^ byte) & 0xFF] ^ (c >> 8);
      return c ^ 0xFFFFFFFFu;
    }

    // A release's archive: a zip of its files in their order, stored (not compressed yet), dated 1980-01-01,
    // with no extra fields, so that packing the same files gives the same bytes. kpp checks the tree hash of
    // what it unpacks, never the archive's own bytes.
    std::string zipOf(const std::vector<ReleaseFile>& files)
    {
      std::string out, central;
      auto u16 = [](std::string& s, uint32_t v) { s += char(v & 0xFF), s += char((v >> 8) & 0xFF); };
      auto u32 = [&](std::string& s, uint32_t v) { u16(s, v & 0xFFFF), u16(s, v >> 16); };
      for (const ReleaseFile& f : files)
      {
        uint32_t offset = uint32_t(out.size()), crc = crc32(f.content), size = uint32_t(f.content.size());
        uint32_t flags = std::any_of(f.path.begin(), f.path.end(), [](char c) { return (unsigned char)c >= 0x80; }) ? 0x0800 : 0; // UTF-8 names
        u32(out, 0x04034b50), u16(out, 20), u16(out, flags), u16(out, 0), u16(out, 0), u16(out, 0x21);
        u32(out, crc), u32(out, size), u32(out, size), u16(out, uint32_t(f.path.size())), u16(out, 0);
        out += f.path;
        out += f.content;
        u32(central, 0x02014b50), u16(central, 0x0314), u16(central, 20), u16(central, flags), u16(central, 0), u16(central, 0), u16(central, 0x21);
        u32(central, crc), u32(central, size), u32(central, size), u16(central, uint32_t(f.path.size()));
        u16(central, 0), u16(central, 0), u16(central, 0), u16(central, 0), u32(central, 0100644u << 16), u32(central, offset);
        central += f.path;
      }
      uint32_t at = uint32_t(out.size());
      out += central;
      u32(out, 0x06054b50), u16(out, 0), u16(out, 0), u16(out, uint32_t(files.size())), u16(out, uint32_t(files.size()));
      u32(out, uint32_t(central.size())), u32(out, at), u16(out, 0);
      return out;
    }

    // JSON as the store keeps it, members in their order: two spaces per level, or on one line (a log's).
    void writeJson(const Json& j, std::string& out, bool oneLine = false, int depth = 0)
    {
      // Before an item: a new line and its indentation, or on one line a space after the comma.
      auto indent = [&](int d, bool first)
      {
        if (!oneLine)
          out += '\n', out.append(size_t(2 * d), ' ');
        else if (!first)
          out += ' ';
      };
      auto string = [&](const std::string& text)
      {
        out += '"';
        for (unsigned char c : text)
          if (c == '"' || c == '\\')
            out += '\\', out += char(c);
          else if (c < 0x20)
          {
            char escaped[8];
            snprintf(escaped, sizeof escaped, "\\u%04x", c);
            out += escaped;
          }
          else
            out += char(c);
        out += '"';
      };
      switch (j.kind)
      {
      case Json::Null: out += "null"; break;
      case Json::Bool: out += j.boolean ? "true" : "false"; break;
      case Json::Number:
      {
        char buffer[32];
        if (j.number == double(int64_t(j.number)))
          snprintf(buffer, sizeof buffer, "%lld", (long long)j.number);
        else
          snprintf(buffer, sizeof buffer, "%.17g", j.number);
        out += buffer;
        break;
      }
      case Json::String: string(j.text); break;
      case Json::Array:
        if (j.items.empty())
        {
          out += "[]";
          break;
        }
        out += '[';
        for (size_t k = 0; k < j.items.size(); ++k)
        {
          if (k)
            out += ',';
          indent(depth + 1, k == 0);
          writeJson(j.items[k], out, oneLine, depth + 1);
        }
        if (!oneLine)
          indent(depth, false);
        out += ']';
        break;
      case Json::Object:
        if (j.members.empty())
        {
          out += "{}";
          break;
        }
        out += '{';
        for (size_t k = 0; k < j.members.size(); ++k)
        {
          if (k)
            out += ',';
          indent(depth + 1, k == 0);
          string(j.members[k].first);
          out += ": ";
          writeJson(j.members[k].second, out, oneLine, depth + 1);
        }
        if (!oneLine)
          indent(depth, false);
        out += '}';
        break;
      }
    }

    // A registry name (library-registry.md, "What a library is"): lowercase letters, digits and _, starting
    // with a letter, 2 to 48 characters; it is the library's scope qualifier (zlib::).
    bool registryName(const std::string& name)
    {
      return name.size() >= 2 && name.size() <= 48 && islower((unsigned char)name[0]) &&
             std::all_of(name.begin(), name.end(), [](char c) { return islower((unsigned char)c) || isdigit((unsigned char)c) || c == '_'; });
    }

    // An SPDX licence expression's form (https://spdx.github.io/spdx-spec/v2.3/SPDX-license-expressions/):
    // identifiers (letters, digits, '.', '-', a '+' at the end; LicenseRef-...) joined by AND and OR, an
    // exception after WITH, parentheses. Whether each identifier is on SPDX's list is not checked.
    bool spdxExpression(const std::string& text)
    {
      std::vector<std::string> tokens;
      for (size_t at = 0; at < text.size();)
      {
        char c = text[at];
        if (c == ' ')
          ++at;
        else if (c == '(' || c == ')')
          tokens.push_back(std::string(1, c)), ++at;
        else
        {
          size_t end = at;
          while (end < text.size() && (isalnum((unsigned char)text[end]) || text[end] == '.' || text[end] == '-' || text[end] == '+'))
            ++end;
          if (end == at)
            return false;
          tokens.push_back(text.substr(at, end - at));
          at = end;
        }
      }
      // expression := term ((AND | OR) term)*; term := '(' expression ')' | identifier [WITH identifier]
      size_t i = 0;
      auto identifier = [&](const std::string& t) { return t != "AND" && t != "OR" && t != "WITH" && t != "(" && t != ")"; };
      std::function<bool(int)> expression = [&](int depth) -> bool
      {
        for (;;)
        {
          if (i >= tokens.size() || depth > 32)
            return false;
          if (tokens[i] == "(")
          {
            ++i;
            if (!expression(depth + 1) || i >= tokens.size() || tokens[i] != ")")
              return false;
            ++i;
          }
          else
          {
            if (!identifier(tokens[i]))
              return false;
            ++i;
            if (i < tokens.size() && tokens[i] == "WITH")
            {
              if (++i >= tokens.size() || !identifier(tokens[i]))
                return false;
              ++i;
            }
          }
          if (i < tokens.size() && (tokens[i] == "AND" || tokens[i] == "OR"))
          {
            ++i;
            continue;
          }
          return true;
        }
      };
      return expression(0) && i == tokens.size();
    }

    // A version's order: its numbers, then the revision.
    struct Ordered
    {
      std::vector<unsigned long> numbers;
      long revision = 0;
      bool operator<(const Ordered& other) const { return numbers != other.numbers ? numbers < other.numbers : revision < other.revision; }
    };

    std::string utcNow(const char* format)
    {
      std::time_t now = std::time(nullptr);
      std::tm utc{};
#ifdef _WIN32
      gmtime_s(&utc, &now);
#else
      gmtime_r(&now, &utc);
#endif
      char buffer[64];
      strftime(buffer, sizeof buffer, format, &utc);
      return buffer;
    }

    // OpenSSH's ssh-keygen, which signs a release: on PATH, else Windows' own (System32\OpenSSH).
    fs::path sshKeygen()
    {
      fs::path found = host::findOnPath("ssh-keygen");
#ifdef _WIN32
      std::error_code ec;
      if (const char* windows = getenv("SystemRoot"); found.empty() && windows &&
                                                       fs::is_regular_file(fs::path(windows) / "System32" / "OpenSSH" / "ssh-keygen.exe", ec))
        found = fs::path(windows) / "System32" / "OpenSSH" / "ssh-keygen.exe";
#endif
      return found;
    }

    // The maintainer's key: --key, else KPP_PUBLISH_KEY, else ~/.ssh/id_ed25519.
    fs::path signingKey(const std::string& given)
    {
      if (!given.empty())
        return fs::absolute(given);
      if (const char* key = getenv("KPP_PUBLISH_KEY"); key && *key)
        return fs::absolute(key);
#ifdef _WIN32
      const char* home = getenv("USERPROFILE");
#else
      const char* home = getenv("HOME");
#endif
      return home ? fs::path(home) / ".ssh" / "id_ed25519" : fs::path();
    }

    // The text a release's signature is over (kppnet/registry/layout.md, ".sig"): its name, version, revision
    // and tree hash, a line each after the format's.
    std::string signedText(const KppLibrary& l, long revision, const std::string& tree)
    {
      return "kpp release 1\nname " + l.name + "\nversion " + l.version + "\nrevision " + std::to_string(revision) + "\ntree " + tree + "\n";
    }

    // An option's default as the index keeps it: a bool's and an int's as JSON's, a string's as text.
    Json optionDefault(const Option& o)
    {
      if (o.type == "bool")
        return Json(o.defaultValue == "true");
      if (o.type == "int")
        return Json(strtoll(o.defaultValue.c_str(), nullptr, 0));
      return Json(o.defaultValue);
    }

    int fail(const std::string& message)
    {
      fprintf(stderr, "error: kpp publish: %s\n", message.c_str());
      return 1;
    }
  }

  // kpp publish [NAME] --store DIR [--key FILE] [--breaking] [--no-server]: the library this project is (NAME
  // when it declares several) built, its tests run, then its release packed, signed and written into the store.
  int publishLibrary(const fs::path& root, int argc, char** argv)
  {
    std::string storeArgument, keyArgument, named;
    bool breaking = false;
    Request request;
    for (int i = 2; i < argc; ++i)
    {
      std::string arg = argv[i];
      if ((arg == "--store" || arg == "--key") && i + 1 < argc)
        (arg == "--store" ? storeArgument : keyArgument) = argv[++i];
      else if (arg == "--breaking")
        breaking = true;
      else if (arg == "--no-server")
        request.server = false;
      else if (arg.empty() || arg[0] == '-' || !named.empty())
      {
        fprintf(stderr, "error: kpp publish [NAME] --store DIR [--key FILE] [--breaking] [--no-server]: %s is not one of its arguments%s\n", arg.c_str(),
                arg == "--store" || arg == "--key" ? " (it needs a value)" : "");
        return 2;
      }
      else
        named = arg;
    }
    if (storeArgument.empty())
      return fail("publishing to kpp.net is not built yet (its service, registry.cgi, comes after phase 0); --store DIR writes the release into a "
                  "store in a directory, which kpp reads with --registry DIR");
    fs::path store = fs::absolute(storeArgument).lexically_normal();
    if (!UserSettings().load(root))
      return 1;
    Description d;
    if (!describe(root, request, d) || !resolveUses(root, request, d))
      return 1;
    const KppLibrary* library = nullptr;
    std::string declared;
    for (const KppLibrary& l : d.libraries)
    {
      declared += (declared.empty() ? "" : ", ") + l.name;
      if (named.empty() ? d.libraries.size() == 1 : l.name == named)
        library = &l;
    }
    if (!library)
      return fail(d.libraries.empty()  ? (root / "build.kpp").string() + " declares no library (project.library(NAME))"
                  : named.empty()      ? (root / "build.kpp").string() + " declares the libraries " + declared + ": name the one to publish"
                                       : (root / "build.kpp").string() + " declares no library " + named + " (it declares " + declared + ")");
    const KppLibrary& l = *library;
    std::string file = (root / "build.kpp").string();

    // What needs no build: the name, the version and revision, the licence, the page's and a port's fields, the uses.
    if (!registryName(l.name))
      return fail(file + ": the library " + l.name + " cannot be published under its name: a registry name is lowercase letters, digits and _, "
                  "starting with a letter, 2 to 48 characters (stb_image, sdl3_mixer), since it is the library's scope qualifier");
    std::vector<unsigned long> numbers;
    if (!versionNumbers(l.version, numbers) || std::count(l.version.begin(), l.version.end(), '.') != 2)
      return fail(file + ": the library " + l.name + " has version \"" + l.version + "\": a release's version is major.minor.patch (1.3.2)");
    char* end = nullptr;
    long revision = l.revision.empty() ? 0 : strtol(l.revision.c_str(), &end, 10);
    if (!l.revision.empty() && (*end || revision < 0))
      return fail(file + ": the library " + l.name + " has revision " + l.revision + ": a revision is 0 or more");
    if (l.license.empty() || !spdxExpression(l.license))
      return fail(file + ": the library " + l.name + (l.license.empty() ? " has no license" : " has license \"" + l.license + "\"") +
                  ": a release's license is an SPDX expression (MIT, Zlib AND Apache-2.0 WITH LLVM-exception)");
    std::vector<unsigned long> kpp;
    if (!l.minimumKpp.empty() && !versionNumbers(l.minimumKpp, kpp))
      return fail(file + ": the library " + l.name + " has minimumKpp \"" + l.minimumKpp + "\", not major.minor.patch");
    for (const std::string* url : {&l.homepage, &l.repository, &l.upstream.url})
      if (!url->empty() && url->rfind("https://", 0) != 0)
        return fail(file + ": the library " + l.name + " gives " + *url + ", and its homepage, repository and upstream URL are https:// URLs");
    const KppLibrary::Upstream& u = l.upstream;
    bool upstream = !u.name.empty() || !u.version.empty() || !u.url.empty() || !u.sha256.empty();
    if (upstream && (u.name.empty() || u.version.empty() || u.url.empty() || u.sha256.size() != 64 ||
                     u.sha256.find_first_not_of("0123456789abcdef") != std::string::npos))
      return fail(file + ": the library " + l.name + "'s upstream(NAME, VERSION, URL, SHA256) needs all four, the SHA-256 of upstream's archive as 64 "
                  "lowercase hex digits");
    if (!l.converter.empty() && !versionNumbers(l.converter, kpp))
      return fail(file + ": the library " + l.name + " has converter \"" + l.converter + "\": the kpp version whose converter wrote it, major.minor.patch");
    for (const std::string& line : {l.summary, l.homepage, l.repository})
      if (line.find('\n') != std::string::npos)
        return fail(file + ": the library " + l.name + "'s summary, homepage and repository are one line each");
    for (const Use& use : l.uses)
      if (!use.path.empty())
        return fail(file + ": the library " + l.name + " uses " + use.name + " by local(\"" + use.path + "\"), which its users do not have: a "
                    "published library names a registry library, use(\"" + use.name + "\", \"MINIMUM\")");

    // The store's index of the library: its last release comes before this one.
    fs::path indexPath = store / "index" / (l.name + ".json");
    Json index = Json::object();
    std::error_code ec;
    if (fs::exists(indexPath, ec))
    {
      std::string text;
      readBytes(indexPath, text);
      JsonParser parser{text};
      index = parser.value();
      if (!parser.ok || index.kind != Json::Object || index["releases"].kind != Json::Array)
        return fail(indexPath.string() + " is not a library's index (kppnet/registry/layout.md)");
    }
    else
      index.set("name", l.name).set("releases", Json::array());
    Ordered ordered{numbers, revision};
    const Json* previous = nullptr; // the last revision of this version
    for (const Json& r : index["releases"].items)
    {
      Ordered other;
      versionNumbers(r["version"].text, other.numbers);
      other.revision = long(r["revision"].integer());
      std::string shown = r["version"].text + "#" + std::to_string(other.revision);
      if (!(other < ordered))
        return fail(store.string() + " has " + l.name + " " + shown + ", and a release comes after the last one: " + l.version + "#" +
                    std::to_string(revision) + " " + (ordered < other ? "is older" : "is published") +
                    " (a new revision is revision(N) in build.kpp, a new version its version)");
      if (other.numbers == numbers)
        previous = &r;
    }
    // A revision adds and does not take away (library-registry.md, "The package revision"): every option of the
    // version's last revision is still there, of the same type, unless --breaking says a kpp change forced it.
    std::vector<std::string> broken;
    if (previous)
      for (const Json& o : (*previous)["options"].items)
      {
        auto same = std::find_if(l.options.begin(), l.options.end(), [&](const Option& mine) { return mine.name == o["name"].text; });
        if (same == l.options.end())
          broken.push_back("the option " + o["name"].text + " is gone");
        else if (same->type != o["type"].text)
          broken.push_back("the option " + o["name"].text + " was " + o["type"].text + " and is " + same->type);
      }
    if (!broken.empty() && !breaking)
    {
      std::string list;
      for (const std::string& b : broken)
        list += (list.empty() ? "" : "; ") + b;
      return fail(l.name + " " + l.version + "#" + std::to_string(revision) + " takes away what its revision " +
                  std::to_string((*previous)["revision"].integer()) + " has: " + list +
                  ". A revision adds and does not break; --breaking publishes it when a kpp language change forced it");
    }

    // The key, and ssh-keygen to sign with it, before anything is built.
    fs::path keygen = sshKeygen(), key = signingKey(keyArgument);
    if (keygen.empty())
      return fail("it signs the release with OpenSSH's ssh-keygen, which is not on PATH");
    if (key.empty() || !fs::is_regular_file(key, ec))
      return fail("it signs the release with your SSH key (Ed25519), and " + (key.empty() ? std::string("there is none") : key.string() + " is not there") +
                  ": --key FILE, or KPP_PUBLISH_KEY, or ~/.ssh/id_ed25519");
    fs::path work = root / "build" / "kpp" / "publish";
    fs::create_directories(work, ec);
    std::string why, fingerprint;
    {
      fs::path listed = work / "key.txt";
      fs::remove(listed, ec);
      host::Run how;
      how.appendTo = listed;
      int code = host::run(keygen.string(), {"-l", "-f", key.string()}, how, why);
      std::string text;
      readBytes(listed, text);
      // "256 SHA256:... comment (ED25519)"
      size_t first = text.find(' '), second = first == std::string::npos ? first : text.find(' ', first + 1);
      if (code != 0 || second == std::string::npos)
        return fail("ssh-keygen -l -f " + key.string() + " did not read the key (exit " + std::to_string(code) + "): " + why + text);
      fingerprint = text.substr(first + 1, second - first - 1);
      std::string type = text.substr(text.rfind('(') == std::string::npos ? text.size() : text.rfind('('));
      if (type.rfind("(ED25519", 0) != 0)
        return fail(key.string() + " is a " + type.substr(0, type.find(')') + 1) + " key, and kpp.net takes Ed25519 keys (ssh-keygen -t ed25519, or "
                    "ed25519-sk for a hardware key)");
    }

    // Its files, their manifest and tree hash, and its archive.
    ReleaseFiles collected(root, l);
    std::string error;
    if (!collected.add("build.kpp", "build.kpp", error))
      return fail(error);
    for (const std::string& r : l.roots)
      if (!collected.add(r, "its root", error))
        return fail(file + ": " + error);
    for (const std::string& r : l.releasePaths)
      if (!collected.add(r, "its release path", error))
        return fail(file + ": " + error);
    bool licence = false;
    for (fs::directory_iterator it(root, ec), last; !ec && it != last; it.increment(ec))
    {
      std::string name = utf8(it->path().filename());
      if (name[0] != '.' && topDocument(name) && it->symlink_status(ec).type() == fs::file_type::regular)
      {
        licence = licence || licenceText(name);
        if (!collected.add(name, "its readme or licence", error))
          return fail(error);
      }
    }
    if (!licence)
      return fail("a release holds the library's licence text, and " + root.string() + " has no LICENSE, LICENCE or COPYING file at its top");
    std::vector<ReleaseFile> files;
    if (!collected.finish(files, error))
      return fail(error);
    size_t total = 0;
    for (const ReleaseFile& f : files)
      total += f.content.size();
    if (total > (size_t(64) << 20) || files.size() > 65535)
      return fail("the release holds " + std::to_string(files.size()) + " files of " + std::to_string(total) +
                  " bytes, over a release's limit of 65535 files and 64 MiB");
    // Its tests, in the debug configuration (its build\ is no part of the release).
    const Configuration* debug = findConfiguration(d, "debug");
    if (!debug)
      return fail(file + " has no debug configuration to test the library in");
    if (runTests(root, d, *debug, {l.name}, request) != 0)
      return fail("the tests of " + l.name + " failed (above): a library is published with its tests passing");
    std::string manifest = manifestOf(files), tree = "sha256-tree:" + Sha256::of(manifest);
    std::string hex = tree.substr(strlen("sha256-tree:")), zip = zipOf(files);
    files.clear();

    // The signature (ssh-keygen -Y sign, OpenSSH's format), over the name, version, revision and tree hash.
    fs::path message = work / (l.name + "-" + l.version + "-" + std::to_string(revision) + ".release"), signature = message;
    signature += ".sig";
    fs::remove(signature, ec);
    if (!writeBytes(message, signedText(l, revision, tree), error))
      return fail(error);
    printf("kpp: signing %s %s#%ld with %s (%s)\n", l.name.c_str(), l.version.c_str(), revision, key.string().c_str(), fingerprint.c_str());
    fflush(stdout);
    host::Run signing;
    int code = host::run(keygen.string(), {"-Y", "sign", "-f", key.string(), "-n", "kpp-release", message.string()}, signing, why);
    std::string sig;
    if (code != 0 || !readBytes(signature, sig) || sig.find("-----BEGIN SSH SIGNATURE-----") == std::string::npos)
      return fail("ssh-keygen -Y sign did not sign " + message.string() + " (exit " + std::to_string(code) + ")" + (why.empty() ? "" : ": " + why));

    // Into the store: the archive, its manifest and the signature (write once: an archive already there is
    // the same files), then the index, then the log.
    fs::path archives = store / "archives" / hex.substr(0, 2);
    fs::path archive = archives / (hex + ".zip"), manifestFile = archives / (hex + ".manifest"), sigFile = archives / (hex + ".sig");
    std::string there;
    if (fs::exists(manifestFile, ec) && (!readBytes(manifestFile, there) || there != manifest))
      return fail(manifestFile.string() + " is there and is not this release's manifest: the store is damaged (tree_hash.py verify)");
    if (!fs::exists(archive, ec) && !writeBytes(archive, zip, error))
      return fail(error);
    if (!fs::exists(manifestFile, ec) && !writeBytes(manifestFile, manifest, error))
      return fail(error);
    if (!writeBytes(sigFile, sig, error))
      return fail(error);
    std::string archived;
    readBytes(archive, archived);
    std::string relative = "archives/" + hex.substr(0, 2) + "/" + hex;
    Json entry = Json::object();
    entry.set("version", l.version).set("revision", revision).set("tree", tree).set("archive", relative + ".zip");
    entry.set("archive_sha256", Sha256::of(archived)).set("size", archived.size());
    entry.set("kpp", l.minimumKpp.empty() ? Json() : Json(l.minimumKpp)).set("license", l.license);
    if (!l.platforms.empty())
    {
      Json targets = Json::array();
      for (const std::string& p : l.platforms)
        targets.push(p);
      entry.set("targets", targets);
    }
    entry.set("unscoped", l.unscoped);
    Json dependencies = Json::array();
    for (const Use& use : l.uses)
    {
      Json dependency = Json::object();
      dependency.set("name", use.name);
      if (!use.minimum.empty())
        dependency.set("min", use.minimum);
      dependencies.push(dependency);
    }
    entry.set("dependencies", dependencies);
    Json options = Json::array();
    for (const Option& o : l.options)
    {
      Json option = Json::object();
      option.set("name", o.name).set("type", o.type);
      if (o.required)
        option.set("required", true);
      else
        option.set("default", optionDefault(o));
      if (!o.allowed.empty())
      {
        Json values = Json::array();
        for (const std::string& v : o.allowed)
          values.push(v);
        option.set("values", values);
      }
      option.set("description", o.description);
      options.push(option);
    }
    entry.set("options", options);
    for (const auto& [field, value] : {std::pair<const char*, const std::string*>{"summary", &l.summary}, {"homepage", &l.homepage},
                                       {"repository", &l.repository}})
      if (!value->empty())
        entry.set(field, *value);
    if (!l.authors.empty())
    {
      Json authors = Json::array();
      for (const std::string& a : l.authors)
        authors.push(a);
      entry.set("authors", authors);
    }
    if (upstream)
    {
      Json from = Json::object();
      from.set("name", u.name).set("version", u.version).set("url", u.url).set("sha256", u.sha256);
      entry.set("upstream", from);
    }
    if (!l.converter.empty())
      entry.set("converter", l.converter);
    if (!broken.empty())
      entry.set("breaking", true);
    std::string published = utcNow("%Y-%m-%dT%H:%M:%SZ");
    entry.set("published", published).set("publisher", fingerprint).set("signature", relative + ".sig");
    entry.set("checks", Json::array()).set("yanked", Json());
    for (auto& [name, value] : index.members)
      if (name == "releases")
        value.push(entry);
    std::string indexText;
    writeJson(index, indexText);
    indexText += '\n';
    if (fs::path config = store / "index" / "config.json"; !fs::exists(config, ec))
      if (!writeBytes(config, "{\"format\": 1, \"hash\": \"sha256-tree\", \"archives\": \"archives/\"}\n", error))
        return fail(error);
    if (!writeBytes(indexPath, indexText, error))
      return fail(error);
    Json logged = Json::object();
    logged.set("time", published).set("action", "publish").set("name", l.name).set("version", l.version).set("revision", revision);
    logged.set("tree", tree).set("publisher", fingerprint);
    std::string line;
    writeJson(logged, line, true);
    fs::path log = store / "log" / (utcNow("%Y-%m") + ".jsonl");
    fs::create_directories(log.parent_path(), ec);
    FILE* appended = host::openFile(log, "ab");
    line += '\n';
    bool written = appended && fwrite(line.data(), 1, line.size(), appended) == line.size();
    if (appended)
      written = fclose(appended) == 0 && written;
    if (!written)
      return fail("cannot append to " + log.string());
    printf("kpp: published %s %s#%ld (%s) into %s\n", l.name.c_str(), l.version.c_str(), revision, tree.c_str(), store.string().c_str());
    return 0;
  }
}
