// What kpp publish (Release.cpp) and the reading of a registry's store (Registry.cpp) share: a release's files, their
// manifest (kppnet/registry/tree_hash.py's), and its archive, a zip that kpp writes stored and reads stored or
// deflated (tree_hash.py pack's are; RFC 1951's inflate below).
#include "Project/Internal.hpp"
#include "sha256.hpp"
#include <array>

namespace projects
{
  std::string utf8Path(const fs::path& path)
  {
    std::u8string text = path.generic_u8string();
    return std::string(text.begin(), text.end());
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

  bool writeBytes(const fs::path& path, const std::string& bytes, std::string& error)
  {
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    fs::path partial = path;
    partial += ".partial-" + std::to_string(host::processId()); // (two kpp may write the same file at once)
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

  bool filesOf(const fs::path& directory, std::vector<ReleaseFile>& files, std::string& error, bool (*left)(const std::string& path))
  {
    std::error_code ec;
    std::map<std::string, fs::path> found; // by path: sorted by its bytes
    fs::path base = fs::absolute(directory, ec).lexically_normal();
    fs::recursive_directory_iterator it(base, fs::directory_options::none, ec), end;
    for (; !ec && it != end; it.increment(ec))
    {
      fs::file_status s = it->symlink_status(ec);
      if (ec)
        break;
      if (left && left(utf8Path(it->path().lexically_relative(base))))
      {
        if (fs::is_directory(s))
          it.disable_recursion_pending();
        continue;
      }
      if (fs::is_directory(s))
        continue;
      if (!fs::is_regular_file(s))
      {
        error = it->path().string() + " is a symbolic link or another file that is not a regular one";
        return false;
      }
      found.emplace(utf8Path(it->path().lexically_relative(base)), it->path());
    }
    if (ec)
    {
      error = "cannot list " + base.string() + ": " + ec.message();
      return false;
    }
    std::map<std::string, std::string> lowered;
    for (const auto& [path, full] : found)
    {
      std::string folded = path;
      for (char& c : folded)
        c = char(tolower((unsigned char)c));
      if (auto [at, added] = lowered.emplace(folded, path); !added)
      {
        error = at->second + " and " + path + " in " + base.string() + " differ only in letter case";
        return false;
      }
      ReleaseFile& f = files.emplace_back(ReleaseFile{path, full, {}});
      if (!readBytes(full, f.content))
      {
        error = "cannot read " + full.string();
        return false;
      }
    }
    return true;
  }

  // The registry's manifest of a release's files (tree_hash.py's): a line per file, `<sha256 of its content> <size>
  // <path>\n`, the content as stored; the tree hash is the SHA-256 of the manifest.
  bool copyLeaves(const std::string& path)
  {
    for (size_t at = 0; at < path.size();)
    {
      if (path[at] == '.')
        return true;
      at = std::min(path.find('/', at), path.size()) + 1;
    }
    std::string top = path.substr(0, path.find('/'));
    return top == "build" || top == "libraries" || path == "build.kpp.user" || path == "build.lock";
  }

  bool writeFiles(const fs::path& directory, const std::vector<ReleaseFile>& files, bool readOnly, std::string& error)
  {
    std::error_code ec;
    for (const ReleaseFile& f : files)
    {
      fs::path to = directory / host::pathOfUtf8(f.path);
      fs::create_directories(to.parent_path(), ec);
      FILE* out = host::openFile(to, "wb");
      bool written = out && fwrite(f.content.data(), 1, f.content.size(), out) == f.content.size();
      if (out)
        written = fclose(out) == 0 && written;
      if (!written)
      {
        error = "cannot write " + to.string();
        return false;
      }
      if (readOnly)
        fs::permissions(to, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write, fs::perm_options::remove, ec);
    }
    return true;
  }

  std::string manifestOf(const std::vector<ReleaseFile>& files)
  {
    std::string manifest;
    for (const ReleaseFile& f : files)
      manifest += Sha256::of(f.content) + " " + std::to_string(f.content.size()) + " " + f.path + "\n";
    return manifest;
  }

  std::string treeHashOf(const std::string& manifest) { return "sha256-tree:" + Sha256::of(manifest); }

  uint32_t crc32(std::string_view data)
  {
    static const auto table = []
    {
      std::array<uint32_t, 256> t{};
      for (uint32_t n = 0; n < 256; ++n)
      {
        uint32_t c = n;
        for (int k = 0; k < 8; ++k)
          c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        t[n] = c;
      }
      return t;
    }();
    uint32_t c = 0xFFFFFFFFu;
    for (unsigned char byte : data)
      c = table[(c ^ byte) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
  }

  // A release's archive: a zip of its files in their order, stored (not compressed yet), dated 1980-01-01, with no
  // extra fields, so that packing the same files gives the same bytes. kpp checks the tree hash of what it unpacks.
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

  namespace
  {
    // RFC 1951's inflate, after zlib's contrib/puff: canonical Huffman codes decoded a bit at a time. limit is
    // the most it may write (the zip entry's size): more is an error, as is any code that is not deflate's.
    class Inflate
    {
    public:
      Inflate(std::string_view in, size_t limit) : in(in), limit(limit) {}

      bool run(std::string& out)
      {
        for (bool last = false; !last;)
        {
          last = bits(1) == 1;
          uint32_t type = bits(2);
          if (failed)
            return false;
          if (type == 0)
          {
            if (!stored(out))
              return false;
          }
          else if (type == 1)
          {
            if (!fixedBlock(out))
              return false;
          }
          else if (type != 2 || !dynamicBlock(out))
            return false;
        }
        return !failed;
      }

    private:
      struct Huffman
      {
        uint16_t counts[16] = {};
        std::vector<uint16_t> symbols;
      };

      uint32_t bits(int need)
      {
        uint32_t value = buffer;
        while (count < need)
        {
          if (at >= in.size())
          {
            failed = true;
            return 0;
          }
          value |= uint32_t((unsigned char)in[at++]) << count;
          count += 8;
        }
        buffer = value >> need;
        count -= need;
        return value & ((1u << need) - 1);
      }

      // The code of lengths (0: no code), canonical; false when it is over-subscribed. An incomplete one is allowed
      // (a block with one distance code), its missing codes an error where they are met.
      static bool build(Huffman& h, const uint16_t* lengths, int n)
      {
        for (int s = 0; s < n; ++s)
          h.counts[lengths[s]]++;
        h.counts[0] = 0;
        int left = 1;
        for (int length = 1; length < 16; ++length)
        {
          left = (left << 1) - h.counts[length];
          if (left < 0)
            return false;
        }
        uint16_t offsets[16] = {};
        for (int length = 1; length < 15; ++length)
          offsets[length + 1] = uint16_t(offsets[length] + h.counts[length]);
        h.symbols.assign(size_t(n), 0);
        for (int s = 0; s < n; ++s)
          if (lengths[s] != 0)
            h.symbols[offsets[lengths[s]]++] = uint16_t(s);
        return true;
      }

      int decode(const Huffman& h)
      {
        int code = 0, first = 0, index = 0;
        for (int length = 1; length < 16; ++length)
        {
          code |= int(bits(1));
          if (failed)
            return -1;
          int n = h.counts[length];
          if (code - n < first)
            return h.symbols[size_t(index + (code - first))];
          index += n;
          first = (first + n) << 1;
          code <<= 1;
        }
        return -1;
      }

      bool stored(std::string& out)
      {
        buffer = 0, count = 0; // (to the byte boundary)
        if (at + 4 > in.size())
          return false;
        uint32_t length = uint32_t((unsigned char)in[at]) | uint32_t((unsigned char)in[at + 1]) << 8;
        uint32_t check = uint32_t((unsigned char)in[at + 2]) | uint32_t((unsigned char)in[at + 3]) << 8;
        at += 4;
        if (length != (~check & 0xFFFF) || at + length > in.size() || out.size() + length > limit)
          return false;
        out.append(in.substr(at, length));
        at += length;
        return true;
      }

      bool codes(std::string& out, const Huffman& lengthCode, const Huffman& distanceCode)
      {
        static const uint16_t base[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
        static const uint16_t extra[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
        static const uint16_t distanceBase[] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                                193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
        static const uint16_t distanceExtra[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
        for (;;)
        {
          int symbol = decode(lengthCode);
          if (symbol < 0)
            return false;
          if (symbol < 256)
          {
            if (out.size() >= limit)
              return false;
            out += char(symbol);
            continue;
          }
          if (symbol == 256)
            return true;
          symbol -= 257;
          if (symbol >= 29)
            return false;
          size_t length = base[symbol] + bits(extra[symbol]);
          int d = decode(distanceCode);
          if (d < 0 || d >= 30)
            return false;
          size_t distance = distanceBase[d] + bits(distanceExtra[d]);
          if (failed || distance > out.size() || out.size() + length > limit)
            return false;
          for (size_t from = out.size() - distance; length > 0; --length)
            out += out[from++];
        }
      }

      bool fixedBlock(std::string& out)
      {
        static Huffman lengthCode, distanceCode;
        static bool made = false;
        if (!made)
        {
          uint16_t lengths[288];
          for (int s = 0; s < 288; ++s)
            lengths[s] = uint16_t(s < 144 ? 8 : s < 256 ? 9 : s < 280 ? 7 : 8);
          build(lengthCode, lengths, 288);
          for (int s = 0; s < 30; ++s)
            lengths[s] = 5;
          build(distanceCode, lengths, 30);
          made = true;
        }
        return codes(out, lengthCode, distanceCode);
      }

      bool dynamicBlock(std::string& out)
      {
        static const uint8_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        int lengthCount = int(bits(5)) + 257, distanceCount = int(bits(5)) + 1, codeCount = int(bits(4)) + 4;
        if (failed || lengthCount > 286 || distanceCount > 30)
          return false;
        uint16_t lengths[320] = {};
        for (int k = 0; k < codeCount; ++k)
          lengths[order[k]] = uint16_t(bits(3));
        Huffman lengthsCode;
        if (failed || !build(lengthsCode, lengths, 19))
          return false;
        for (int k = 0; k < 19; ++k)
          lengths[k] = 0;
        for (int index = 0; index < lengthCount + distanceCount;)
        {
          int symbol = decode(lengthsCode);
          if (symbol < 0)
            return false;
          if (symbol < 16)
          {
            lengths[index++] = uint16_t(symbol);
            continue;
          }
          uint16_t length = 0;
          int repeat = 0;
          if (symbol == 16)
          {
            if (index == 0)
              return false;
            length = lengths[index - 1];
            repeat = 3 + int(bits(2));
          }
          else
            repeat = symbol == 17 ? 3 + int(bits(3)) : 11 + int(bits(7));
          if (failed || index + repeat > lengthCount + distanceCount)
            return false;
          while (repeat-- > 0)
            lengths[index++] = length;
        }
        if (lengths[256] == 0)
          return false; // (no end of the block)
        Huffman lengthCode, distanceCode;
        if (!build(lengthCode, lengths, lengthCount) || !build(distanceCode, lengths + lengthCount, distanceCount))
          return false;
        return codes(out, lengthCode, distanceCode);
      }

      std::string_view in;
      size_t at = 0, limit = 0;
      uint32_t buffer = 0;
      int count = 0;
      bool failed = false;
    };

    uint32_t u16At(std::string_view s, size_t at) { return uint32_t((unsigned char)s[at]) | uint32_t((unsigned char)s[at + 1]) << 8; }
    uint32_t u32At(std::string_view s, size_t at) { return u16At(s, at) | u16At(s, at + 2) << 16; }

    // Whether text is well-formed UTF-8 (no overlong form, no surrogate, nothing above U+10FFFF).
    bool wellFormed(std::string_view text)
    {
      for (size_t i = 0; i < text.size();)
      {
        unsigned char c = (unsigned char)text[i];
        size_t n = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
        if (n == 0 || i + n > text.size())
          return false;
        uint32_t code = n == 1 ? c : c & (0x7F >> n);
        for (size_t k = 1; k < n; ++k)
        {
          unsigned char next = (unsigned char)text[i + k];
          if ((next & 0xC0) != 0x80)
            return false;
          code = code << 6 | (next & 0x3F);
        }
        static const uint32_t least[] = {0, 0, 0x80, 0x800, 0x10000};
        if (code < least[n] || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF))
          return false;
        i += n;
      }
      return true;
    }

    // A path in an archive that unpacks inside its directory on every platform: UTF-8, parts separated by '/',
    // none empty, `.` or `..`, no '\', ':' or control character, and not too long.
    bool safePath(const std::string& path)
    {
      if (path.empty() || path.size() > 1024 || path[0] == '/' || path.back() == '/' || !wellFormed(path))
        return false;
      for (unsigned char c : path)
        if (c < 0x20 || c == '\\' || c == ':' || c == 0x7F)
          return false;
      for (size_t at = 0; at <= path.size();)
      {
        size_t slash = std::min(path.find('/', at), path.size());
        std::string_view part(path.data() + at, slash - at);
        if (part.empty() || part == "." || part == "..")
          return false;
        at = slash + 1;
      }
      return true;
    }
  }

  bool unzip(const std::string& archive, size_t limit, std::vector<ReleaseFile>& files, std::string& error)
  {
    std::string_view z = archive;
    size_t end = std::string::npos;
    for (size_t at = z.size() >= 22 ? z.size() - 22 : std::string::npos; at != std::string::npos && z.size() - at <= 22 + 65535; --at)
    {
      if (u32At(z, at) == 0x06054b50)
      {
        end = at;
        break;
      }
      if (at == 0)
        break;
    }
    if (end == std::string::npos)
    {
      error = "it is not a zip (no end of its central directory)";
      return false;
    }
    size_t entries = u16At(z, end + 10), size = u32At(z, end + 12), offset = u32At(z, end + 16);
    if (entries == 0xFFFF || offset == 0xFFFFFFFF || offset + size > end)
    {
      error = "its central directory is not where it says (or it is a zip64, which a release is not)";
      return false;
    }
    std::map<std::string, std::string> unpacked, lowered;
    size_t total = 0;
    for (size_t k = 0, at = offset; k < entries; ++k)
    {
      if (at + 46 > end || u32At(z, at) != 0x02014b50)
      {
        error = "its central directory's entry " + std::to_string(k + 1) + " is damaged";
        return false;
      }
      uint32_t flags = u16At(z, at + 8), method = u16At(z, at + 10), crc = u32At(z, at + 16);
      size_t packed = u32At(z, at + 20), length = u32At(z, at + 24), nameLength = u16At(z, at + 28);
      size_t skipped = u16At(z, at + 30) + u16At(z, at + 32), local = u32At(z, at + 42);
      uint32_t attributes = u32At(z, at + 38);
      if (at + 46 + nameLength > end)
      {
        error = "its central directory's entry " + std::to_string(k + 1) + " is damaged";
        return false;
      }
      std::string name(z.substr(at + 46, nameLength));
      at += 46 + nameLength + skipped;
      if (!name.empty() && name.back() == '/' && length == 0)
        continue; // a directory's entry
      uint32_t type = (attributes >> 16) & 0170000;
      if (!safePath(name) || (type != 0 && type != 0100000) || (flags & 1))
      {
        error = "it holds " + name + (flags & 1 ? ", encrypted" : !safePath(name) ? ", a path that does not stay inside its directory" : ", which is no regular file");
        return false;
      }
      if (local + 30 > end || u32At(z, local) != 0x04034b50)
      {
        error = name + "'s local header is damaged";
        return false;
      }
      size_t data = local + 30 + u16At(z, local + 26) + u16At(z, local + 28);
      total += length;
      if (data + packed > end || length > limit || total > limit)
      {
        error = name + "'s data is damaged, or the files are larger than a release's limit";
        return false;
      }
      std::string content;
      if (method == 0 && packed == length)
        content = z.substr(data, packed);
      else if (method != 8 || !Inflate(z.substr(data, packed), length).run(content))
      {
        error = name + (method == 0 || method == 8 ? " does not unpack (damaged)" : " is packed by a method kpp does not read (" + std::to_string(method) + ")");
        return false;
      }
      if (content.size() != length || crc32(content) != crc)
      {
        error = name + "'s content does not match its size and CRC in the archive (damaged)";
        return false;
      }
      std::string folded = name;
      for (char& c : folded)
        c = char(tolower((unsigned char)c));
      if (!lowered.emplace(folded, name).second || unpacked.count(name))
      {
        error = "it holds " + name + " twice, or two paths that differ only in letter case";
        return false;
      }
      unpacked.emplace(name, std::move(content));
    }
    for (auto& [name, content] : unpacked)
      files.push_back(ReleaseFile{name, {}, std::move(content)});
    return true;
  }
}
