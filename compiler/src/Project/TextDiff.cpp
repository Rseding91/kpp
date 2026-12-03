// Line diffs for a project's copies of registry releases (docs/build.md, "build.lock and the copies"): kpp diff's
// unified diff of a copy against the release it came from. The difference is Myers' O(ND) algorithm in linear
// space (the middle snake, as diff-match-patch's bisect), on lines compared without a CR before their LF, since Git
// for Windows may check a copy out with CRLF.
#include "Project/Internal.hpp"
#include <cstdint>
#include <string_view>
#include <unordered_map>

namespace projects
{
  namespace
  {
    // Which lines of a and b are not common to both, by index (the lines as numbers: equal numbers, equal lines).
    class LineDifference
    {
    public:
      LineDifference(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) : deleted(a.size()), inserted(b.size()), a(a), b(b)
      {
        this->compare(0, long(a.size()), 0, long(b.size()));
      }

      std::vector<char> deleted, inserted;

    private:
      // The edits of a[aLo, aHi) into b[bLo, bHi): the common start and end taken off, then split at a point of the
      // shortest edit script's path, each part compared on its own (the depth is the log of the edits').
      void compare(long aLo, long aHi, long bLo, long bHi)
      {
        while (aLo < aHi && bLo < bHi && this->a[size_t(aLo)] == this->b[size_t(bLo)])
          ++aLo, ++bLo;
        while (aLo < aHi && bLo < bHi && this->a[size_t(aHi - 1)] == this->b[size_t(bHi - 1)])
          --aHi, --bHi;
        long x = 0, y = 0;
        if (aLo == aHi || bLo == bHi || !this->bisect(aLo, aHi, bLo, bHi, x, y) || (x == aLo && y == bLo) || (x == aHi && y == bHi))
        {
          for (long i = aLo; i < aHi; ++i)
            this->deleted[size_t(i)] = 1;
          for (long j = bLo; j < bHi; ++j)
            this->inserted[size_t(j)] = 1;
          return;
        }
        this->compare(aLo, x, bLo, y);
        this->compare(x, aHi, y, bHi);
      }

      // Myers' middle snake (Myers 1986, 4b; diff-match-patch's diff_bisect_): the furthest paths from both corners,
      // a step of edits at a time, until they overlap; (x, y) is where the forward path is then, a point on a
      // shortest path. Past COST steps the forward path that got furthest gives the point instead (a split that
      // may cost edits, as GNU diff's too_expensive: two files with nothing in common would take (N+M)^2 / 4).
      bool bisect(long aLo, long aHi, long bLo, long bHi, long& x, long& y)
      {
        static constexpr long COST = 4096;
        const long n = aHi - aLo, m = bHi - bLo, most = (n + m + 1) / 2, offset = most + 1, length = 2 * most + 3, delta = n - m;
        const bool front = delta % 2 != 0;
        this->forward.assign(size_t(length), -1);
        this->backward.assign(size_t(length), -1);
        std::vector<long>& v1 = this->forward;
        std::vector<long>& v2 = this->backward;
        v1[size_t(offset + 1)] = 0;
        v2[size_t(offset + 1)] = 0;
        long k1start = 0, k1end = 0, k2start = 0, k2end = 0;
        for (long d = 0; d < most; ++d)
        {
          if (d > COST)
          {
            long best = -1;
            for (long k = -d + 1 + k1start; k <= d - 1 - k1end; k += 2)
            {
              long fx = v1[size_t(offset + k)], fy = fx - k;
              if (fx >= 0 && fx <= n && fy >= 0 && fy <= m && fx + fy > best)
              {
                best = fx + fy;
                x = aLo + fx;
                y = bLo + fy;
              }
            }
            return best > 0;
          }
          for (long k1 = -d + k1start; k1 <= d - k1end; k1 += 2)
          {
            long at = offset + k1;
            long x1 = k1 == -d || (k1 != d && v1[size_t(at - 1)] < v1[size_t(at + 1)]) ? v1[size_t(at + 1)] : v1[size_t(at - 1)] + 1;
            long y1 = x1 - k1;
            while (x1 < n && y1 < m && this->a[size_t(aLo + x1)] == this->b[size_t(bLo + y1)])
              ++x1, ++y1;
            v1[size_t(at)] = x1;
            if (x1 > n)
              k1end += 2; // (off the right)
            else if (y1 > m)
              k1start += 2; // (off the bottom)
            else if (front)
            {
              long other = offset + delta - k1;
              if (other >= 0 && other < length && v2[size_t(other)] != -1 && x1 >= n - v2[size_t(other)])
              {
                x = aLo + x1;
                y = bLo + y1;
                return true;
              }
            }
          }
          for (long k2 = -d + k2start; k2 <= d - k2end; k2 += 2)
          {
            long at = offset + k2;
            long x2 = k2 == -d || (k2 != d && v2[size_t(at - 1)] < v2[size_t(at + 1)]) ? v2[size_t(at + 1)] : v2[size_t(at - 1)] + 1;
            long y2 = x2 - k2;
            while (x2 < n && y2 < m && this->a[size_t(aHi - 1 - x2)] == this->b[size_t(bHi - 1 - y2)])
              ++x2, ++y2;
            v2[size_t(at)] = x2;
            if (x2 > n)
              k2end += 2;
            else if (y2 > m)
              k2start += 2;
            else if (!front)
            {
              long other = offset + delta - k2;
              if (other >= 0 && other < length && v1[size_t(other)] != -1)
              {
                long x1 = v1[size_t(other)];
                long y1 = offset + x1 - other;
                if (x1 >= n - x2)
                {
                  x = aLo + x1;
                  y = bLo + y1;
                  return true;
                }
              }
            }
          }
        }
        return false;
      }

      const std::vector<uint32_t>& a;
      const std::vector<uint32_t>& b;
      std::vector<long> forward, backward;
    };

    // A line as diffs compare it: without the CR of a CRLF end.
    std::string_view key(std::string_view line)
    {
      if (line.size() >= 2 && line[line.size() - 1] == '\n' && line[line.size() - 2] == '\r')
        return std::string_view(line.data(), line.size() - 2);
      if (!line.empty() && line.back() == '\n')
        line.remove_suffix(1);
      return line;
    }

    // Whether a line ends the text without a line end (a last line without one differs from the same text with one).
    bool unended(std::string_view line) { return line.empty() || line.back() != '\n'; }

    // git's test for a binary file: a NUL in its first 8000 bytes.
    bool binary(const std::string& text) { return text.find('\0') < 8000; }

    // A hunk's range as unified diffs write it: start,count, the start being the line before an empty range, and
    // ,1 left out.
    std::string range(size_t start, size_t count)
    {
      if (count == 1)
        return std::to_string(start + 1);
      return std::to_string(count == 0 ? start : start + 1) + "," + std::to_string(count);
    }
  }

  std::vector<std::string_view> splitLines(std::string_view text)
  {
    std::vector<std::string_view> lines;
    for (size_t at = 0; at < text.size();)
    {
      size_t end = text.find('\n', at);
      end = end == std::string_view::npos ? text.size() : end + 1;
      lines.push_back(text.substr(at, end - at));
      at = end;
    }
    return lines;
  }

  std::vector<LineChange> diffLines(const std::vector<std::string_view>& before, const std::vector<std::string_view>& after)
  {
    // Each distinct line a number (its key, and whether it has a line end).
    std::unordered_map<std::string_view, uint32_t> numbers[2];
    auto number = [&](std::string_view line)
    {
      auto& table = numbers[unended(line) ? 1 : 0];
      return table.emplace(key(line), uint32_t(numbers[0].size() + numbers[1].size())).first->second;
    };
    std::vector<uint32_t> a, b;
    for (std::string_view line : before)
      a.push_back(number(line));
    for (std::string_view line : after)
      b.push_back(number(line));
    LineDifference difference(a, b);
    std::vector<LineChange> changes;
    for (size_t i = 0, j = 0; i < a.size() || j < b.size();)
    {
      if (i < a.size() && j < b.size() && !difference.deleted[i] && !difference.inserted[j])
      {
        ++i, ++j;
        continue;
      }
      LineChange& c = changes.emplace_back(LineChange{i, 0, j, 0});
      while (i < a.size() && difference.deleted[i])
        ++i, ++c.aCount;
      while (j < b.size() && difference.inserted[j])
        ++j, ++c.bCount;
      if (c.aCount == 0 && c.bCount == 0) // (the lines left of each are common to both, in order: never)
      {
        fprintf(stderr, "internal error: the line diff paired %zu lines of one text with %zu of the other\n", a.size(), b.size());
        abort();
      }
    }
    return changes;
  }

  MergedText mergeLines(std::string_view base, std::string_view ours, std::string_view theirs, const MergeNames& names)
  {
    std::vector<std::string_view> a = splitLines(base), o = splitLines(ours), t = splitLines(theirs);
    std::vector<LineChange> mine = diffLines(a, o), theirChanges = diffLines(a, t);
    // The lines that are not the copy's own are written with its line ends: CRLF when each of its lines that ends ends
    // so, else LF (a copy that Git for Windows checked out stays CRLF).
    bool crlf = std::any_of(o.begin(), o.end(), [](std::string_view l) { return !unended(l); }) &&
                std::all_of(o.begin(), o.end(), [](std::string_view l) { return unended(l) || (l.size() >= 2 && l[l.size() - 2] == '\r'); });
    const char* end = crlf ? "\r\n" : "\n";
    MergedText merged;
    bool open = false; // the last line written has no line end: one is added before anything more
    auto write = [&](std::string_view line, bool own)
    {
      if (open)
        merged.text += end;
      open = unended(line);
      if (own || open)
        merged.text += line;
      else
      {
        merged.text += key(line);
        merged.text += end;
      }
    };
    auto marker = [&](const std::string& text)
    {
      if (open)
        merged.text += end;
      open = false;
      merged.text += text;
      merged.text += end;
    };
    auto same = [&](size_t j, size_t ourLength, size_t k, size_t theirLength)
    {
      for (size_t x = 0; x < ourLength && ourLength == theirLength; ++x)
        if (key(o[j + x]) != key(t[k + x]) || unended(o[j + x]) != unended(t[k + x]))
          return false;
      return ourLength == theirLength;
    };
    // i, j and k: the next line of the base, of the copy and of the new release; m and n: the next change of each.
    size_t i = 0, j = 0, k = 0, m = 0, n = 0;
    while (m < mine.size() || n < theirChanges.size())
    {
      // A region of the base: the next change, and every change of either side that overlaps or touches it (changes
      // next to each other are a conflict, as git's are).
      size_t m1 = m, n1 = n, start = 0, stop = 0;
      if (n == theirChanges.size() || (m < mine.size() && mine[m].a <= theirChanges[n].a))
        start = mine[m].a, stop = start + mine[m].aCount, m1 = m + 1;
      else
        start = theirChanges[n].a, stop = start + theirChanges[n].aCount, n1 = n + 1;
      for (bool grew = true; grew;)
      {
        grew = false;
        for (; m1 < mine.size() && mine[m1].a <= stop; ++m1, grew = true)
          stop = std::max(stop, mine[m1].a + mine[m1].aCount);
        for (; n1 < theirChanges.size() && theirChanges[n1].a <= stop; ++n1, grew = true)
          stop = std::max(stop, theirChanges[n1].a + theirChanges[n1].aCount);
      }
      for (; i < start; ++i, ++j, ++k)
        write(o[j], true);
      // Each side's lines for the region: the base's, with that side's changes in it.
      size_t ourLength = stop - start, theirLength = stop - start;
      for (size_t c = m; c < m1; ++c)
        ourLength = ourLength + mine[c].bCount - mine[c].aCount;
      for (size_t c = n; c < n1; ++c)
        theirLength = theirLength + theirChanges[c].bCount - theirChanges[c].aCount;
      if (n1 == n || same(j, ourLength, k, theirLength)) // the copy's change alone, or both the same: the copy's lines
        for (size_t x = 0; x < ourLength; ++x)
          write(o[j + x], true);
      else if (m1 == m) // the new release's change alone
        for (size_t x = 0; x < theirLength; ++x)
          write(t[k + x], false);
      else
      {
        ++merged.conflicts;
        marker("<<<<<<< " + names.ours);
        for (size_t x = 0; x < ourLength; ++x)
          write(o[j + x], true);
        marker("||||||| " + names.base);
        for (size_t x = start; x < stop; ++x)
          write(a[x], false);
        marker("=======");
        for (size_t x = 0; x < theirLength; ++x)
          write(t[k + x], false);
        marker(">>>>>>> " + names.theirs);
      }
      i = stop, j += ourLength, k += theirLength, m = m1, n = n1;
    }
    for (; i < a.size(); ++i, ++j)
      write(o[j], true);
    return merged;
  }

  std::string unifiedDiff(const std::string& path, const std::string* before, const std::string* after)
  {
    static constexpr size_t CONTEXT = 3;
    std::string header = "diff --git a/" + path + " b/" + path + "\n";
    if (!before)
      header += "new file mode 100644\n";
    else if (!after)
      header += "deleted file mode 100644\n";
    std::string empty;
    const std::string& old = before ? *before : empty;
    const std::string& now = after ? *after : empty;
    if (binary(old) || binary(now))
      return old == now && before && after ? "" : header + "Binary files " + (before ? "a/" + path : "/dev/null") + " and " +
                                                    (after ? "b/" + path : "/dev/null") + " differ\n";
    std::vector<std::string_view> a = splitLines(old), b = splitLines(now);
    std::vector<LineChange> changes = diffLines(a, b);
    if (changes.empty())
      return before && after ? "" : header; // (a file new or gone that is empty: git's header alone)
    // The lines added are written with the release's line ends: CRLF when every line of it that ends ends so, else LF
    // (a new file's are LF), so that the diff applies to the release.
    bool crlf = std::any_of(a.begin(), a.end(), [](std::string_view l) { return !unended(l); }) &&
                std::all_of(a.begin(), a.end(), [](std::string_view l) { return unended(l) || (l.size() >= 2 && l[l.size() - 2] == '\r'); });
    std::string text = header + "--- " + (before ? "a/" + path : "/dev/null") + "\n+++ " + (after ? "b/" + path : "/dev/null") + "\n";
    auto line = [&](char mark, std::string_view l, bool added)
    {
      text += mark;
      if (unended(l))
      {
        text += l;
        text += "\n\\ No newline at end of file\n";
        return;
      }
      text += added ? key(l) : l.substr(0, l.size() - 1);
      text += added && crlf ? "\r\n" : "\n";
    };
    for (size_t first = 0; first < changes.size();)
    {
      // A hunk: the changes whose common lines between are at most twice the context, and the context around them.
      size_t last = first;
      while (last + 1 < changes.size() && changes[last + 1].a - (changes[last].a + changes[last].aCount) <= 2 * CONTEXT)
        ++last;
      size_t aStart = changes[first].a - std::min(changes[first].a, CONTEXT);
      size_t bStart = changes[first].b - (changes[first].a - aStart);
      size_t aEnd = std::min(a.size(), changes[last].a + changes[last].aCount + CONTEXT);
      size_t bEnd = changes[last].b + changes[last].bCount + (aEnd - (changes[last].a + changes[last].aCount));
      text += "@@ -" + range(aStart, aEnd - aStart) + " +" + range(bStart, bEnd - bStart) + " @@\n";
      size_t i = aStart;
      for (size_t c = first; c <= last; ++c)
      {
        for (; i < changes[c].a; ++i)
          line(' ', a[i], false);
        for (size_t k = 0; k < changes[c].aCount; ++k)
          line('-', a[changes[c].a + k], false);
        for (size_t k = 0; k < changes[c].bCount; ++k)
          line('+', b[changes[c].b + k], true);
        i = changes[c].a + changes[c].aCount;
      }
      for (; i < aEnd; ++i)
        line(' ', a[i], false);
      first = last + 1;
    }
    return text;
  }
}
