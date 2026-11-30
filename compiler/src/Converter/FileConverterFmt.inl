// FileConverterFmt.inl: FileConverter's members: {fmt}'s calls written as text pieces.

    // design.md 14's rewrite of {fmt}'s calls (OpenTTD's, 2026-11-30), as the printf rewrite does a printf's: a call
    // of `fmt::format` with a literal format, also through FMT_STRING (OpenTTD's Debug, GrfMsg, UserError, FatalError
    // and ShowInfo macros), is toString of pieces, and an `fmt::print` statement print of them: the format's text
    // between its replacement fields as literals (`{{` and `}}` its braces), each field its argument as the piece that
    // writes it so (`{:08X}` hexUpper(x, 8), `{:4.1f}` alignRight(fixed(x, 1), 4), `{:->{}}` alignRight(x, width,
    // '-')). An enumeration's `{}` is its number, as OpenTTD's formatter for enumerations writes it (core/format.hpp),
    // where the declarations give its type. A field the pieces do not write leaves the call as it is (counted):
    // chrono's (`{:%Y-%m-%d}`), binary, a text's precision, `^`, a space or `L`, a width on a value of unknown type.
    struct FmtField
    {
      size_t arg = 0;                                      // the value's argument: the next one for `{}`, N for `{N}`
      size_t widthArg = SIZE_MAX, precisionArg = SIZE_MAX; // a width or precision an argument gives (`{:{}}`)
      int width = -1, precision = -1;
      char fill = ' ', align = 0, sign = 0, type = 0;
      bool alternate = false, zero = false;
    };
    // The format's raw text (its literals' contents, escapes as written) cut at its fields: segments[k] before
    // fields[k], the last after the last; arguments, how many the fields read. False when a field is one the rewrite
    // does not write (unsupported names it).
    static bool splitFmtFormat(const std::string& raw, bool rawLiteral, std::vector<std::string>& segments, std::vector<FmtField>& fields,
                               size_t& arguments, std::string& unsupported)
    {
      std::string segment;
      size_t next = 0;
      bool automatic = false, manual = false;
      arguments = 0;
      // an argument's index at p: digits, or none for the next one
      auto index = [&](size_t& p, size_t& out) -> bool
      {
        if (p < raw.size() && isdigit((unsigned char)raw[p]))
        {
          out = 0;
          while (p < raw.size() && isdigit((unsigned char)raw[p]))
            out = out * 10 + size_t(raw[p++] - '0');
          manual = true;
        }
        else if (p < raw.size() && (isalpha((unsigned char)raw[p]) || raw[p] == '_'))
        {
          unsupported = "a named argument";
          return false;
        }
        else
        {
          out = next++;
          automatic = true;
        }
        arguments = std::max(arguments, out + 1);
        return true;
      };
      auto number = [&](size_t& p)
      {
        int n = 0;
        while (p < raw.size() && isdigit((unsigned char)raw[p]))
          n = n * 10 + (raw[p++] - '0');
        return n;
      };
      // a width or precision: digits, or an argument's index in braces
      auto amount = [&](size_t& p, int& value, size_t& arg) -> bool
      {
        if (p < raw.size() && isdigit((unsigned char)raw[p]))
        {
          value = number(p);
          return true;
        }
        if (p >= raw.size() || raw[p] != '{')
          return false;
        ++p;
        if (!index(p, arg))
          return false;
        if (p >= raw.size() || raw[p] != '}')
          return false;
        ++p;
        return true;
      };
      for (size_t k = 0; k < raw.size(); ++k)
      {
        char c = raw[k];
        if (c == '\\' && k + 1 < raw.size() && !rawLiteral)
        {
          segment += raw.substr(k, 2);
          ++k;
          continue;
        }
        if ((c == '{' || c == '}') && k + 1 < raw.size() && raw[k + 1] == c)
        {
          segment += c;
          ++k;
          continue;
        }
        if (c == '}')
        {
          unsupported = "a } that closes no field";
          return false;
        }
        if (c != '{')
        {
          segment += c;
          continue;
        }
        FmtField f;
        size_t p = k + 1;
        if (!index(p, f.arg))
          return false;
        if (p < raw.size() && raw[p] == ':')
        {
          ++p;
          auto isAlign = [](char a) { return a == '<' || a == '>' || a == '^'; };
          if (p + 1 < raw.size() && isAlign(raw[p + 1]) && raw[p] != '{' && raw[p] != '}' && raw[p] != '\\' && (unsigned char)raw[p] < 0x80)
          {
            f.fill = raw[p];
            f.align = raw[p + 1];
            p += 2;
          }
          else if (p < raw.size() && isAlign(raw[p]))
            f.align = raw[p++];
          if (p < raw.size() && (raw[p] == '+' || raw[p] == '-' || raw[p] == ' '))
            f.sign = raw[p++];
          if (p < raw.size() && raw[p] == '#')
          {
            f.alternate = true;
            ++p;
          }
          if (p < raw.size() && raw[p] == '0')
          {
            f.zero = true;
            ++p;
          }
          if (p < raw.size() && (isdigit((unsigned char)raw[p]) || raw[p] == '{') && !amount(p, f.width, f.widthArg))
          {
            unsupported = "a width the rewrite does not read";
            return false;
          }
          if (p < raw.size() && raw[p] == '.' && !amount(++p, f.precision, f.precisionArg))
          {
            unsupported = "a precision the rewrite does not read";
            return false;
          }
          if (p < raw.size() && raw[p] == 'L')
          {
            unsupported = "the L option";
            return false;
          }
          if (p < raw.size() && raw[p] != '}')
            f.type = raw[p++];
        }
        if (p >= raw.size() || raw[p] != '}')
        {
          size_t close = raw.find('}', k);
          unsupported = "the field " + raw.substr(k, close == std::string::npos ? std::string::npos : close + 1 - k);
          return false;
        }
        if (automatic && manual)
        {
          unsupported = "automatic and numbered fields together";
          return false;
        }
        segments.push_back(segment);
        segment.clear();
        fields.push_back(f);
        k = p;
      }
      segments.push_back(segment);
      return true;
    }
    // What a field's argument is, for the piece that writes it as {fmt} did: by its literal, or by the
    // declarations (plainTypeOf); Unknown where they do not say. An enumeration's underlying type is the
    // integer it is written as (int32_t where the enumeration names none, as C++ chooses for its values).
    enum class FmtKind
    {
      Unknown,
      Signed,
      Unsigned,
      Floating,
      Text,
      Bool,
      Char,
      Enumeration,
      Class // (its appendTo writes it: OpenTTD's StrongType and PoolID need one, where fmt wrote their base())
    };
    FmtKind fmtKindOfType(Type* type, std::string& underlying, int depth = 0)
    {
      while (type && (type->kind == NodeKind::ConstType || type->kind == NodeKind::LRefType || type->kind == NodeKind::RRefType))
        type = type->kind == NodeKind::ConstType ? static_cast<ConstType*>(type)->inner
             : type->kind == NodeKind::LRefType  ? static_cast<LRefType*>(type)->referenced
                                                 : static_cast<RRefType*>(type)->referenced;
      if (!type || depth > 8)
        return FmtKind::Unknown;
      if (type->kind == NodeKind::BuiltinType)
      {
        auto* b = static_cast<BuiltinType*>(type);
        bool isUnsigned = b->isUnsigned || b->keyword == Kw::unsigned_;
        switch (b->keyword)
        {
          case Kw::bool_: return FmtKind::Bool;
          case Kw::char_: return b->isUnsigned ? FmtKind::Unsigned : b->isSigned ? FmtKind::Signed : FmtKind::Char;
          case Kw::float_:
          case Kw::double_: return b->longCount ? FmtKind::Unknown : FmtKind::Floating;
          case Kw::short_:
          case Kw::int_:
          case Kw::long_:
          case Kw::unsigned_:
          case Kw::signed_: return isUnsigned ? FmtKind::Unsigned : FmtKind::Signed;
          default: return FmtKind::Unknown;
        }
      }
      if (type->kind == NodeKind::PointerType)
      {
        Type* pointee = static_cast<PointerType*>(type)->pointee;
        while (pointee && pointee->kind == NodeKind::ConstType)
          pointee = static_cast<ConstType*>(pointee)->inner;
        bool charPointer = pointee && pointee->kind == NodeKind::BuiltinType && static_cast<BuiltinType*>(pointee)->keyword == Kw::char_ &&
                           !static_cast<BuiltinType*>(pointee)->isUnsigned && !static_cast<BuiltinType*>(pointee)->isSigned;
        return charPointer ? FmtKind::Text : FmtKind::Unknown;
      }
      if (type->kind != NodeKind::NamedType)
        return FmtKind::Unknown;
      if (isStdStringType(type))
        return FmtKind::Text;
      auto* named = static_cast<NamedType*>(type);
      const QualifiedName& name = named->name;
      for (const NamePart& part : name.parts)
        if (part.symbol == UINT32_MAX)
          return FmtKind::Unknown;
      if (name.parts.size() == 2 && symbols.name(name.parts[0].symbol) == "std" && symbols.name(name.parts[1].symbol) == "string_view")
        return FmtKind::Text;
      std::string exact = exactIntegerName(type);
      if (!exact.empty() && exact != "char")
        return exact[0] == 'u' || exact == "size_t" ? FmtKind::Unsigned : FmtKind::Signed;
      Decl* d = named->resolved;
      // (glibc's sys/types.h names, which OpenTTD's code uses on Unix and the conversion does not read)
      if (!d && name.parts.size() == 1)
      {
        std::string_view n = symbols.name(name.parts[0].symbol);
        if (n == "uint" || n == "ushort" || n == "ulong")
          return FmtKind::Unsigned;
      }
      if (d && d->kind == NodeKind::UsingAliasDecl)
        return fmtKindOfType(static_cast<UsingAliasDecl*>(d)->type, underlying, depth + 1);
      if (d && d->kind == NodeKind::VariableDecl && (d->flags & DF_Typedef))
        return fmtKindOfType(static_cast<VariableDecl*>(d)->type, underlying, depth + 1);
      if (d && d->kind == NodeKind::EnumDecl)
      {
        Type* written = static_cast<EnumDecl*>(d)->underlying;
        if (!written)
        {
          underlying = "int32_t";
          return FmtKind::Enumeration;
        }
        std::string inner;
        FmtKind kind = fmtKindOfType(written, inner, depth + 1);
        if (kind != FmtKind::Signed && kind != FmtKind::Unsigned)
          return FmtKind::Unknown;
        underlying = exactIntegerName(written);
        // (`unsigned char`, `signed char`: fmt's integers, which exactIntegerName leaves unnamed)
        Type* plain = written;
        while (plain && plain->kind == NodeKind::ConstType)
          plain = static_cast<ConstType*>(plain)->inner;
        if (underlying.empty() && plain && plain->kind == NodeKind::BuiltinType && static_cast<BuiltinType*>(plain)->keyword == Kw::char_)
          underlying = kind == FmtKind::Unsigned ? "uint8_t" : "int8_t";
        return underlying.empty() ? FmtKind::Unknown : FmtKind::Enumeration;
      }
      return d && d->kind == NodeKind::ClassDecl ? FmtKind::Class : FmtKind::Unknown;
    }
    // The class a type names (through aliases and typedefs), or null.
    ClassDecl* fmtClassOf(Type* type, int depth = 0)
    {
      while (type && (type->kind == NodeKind::ConstType || type->kind == NodeKind::LRefType || type->kind == NodeKind::RRefType))
        type = type->kind == NodeKind::ConstType ? static_cast<ConstType*>(type)->inner
             : type->kind == NodeKind::LRefType  ? static_cast<LRefType*>(type)->referenced
                                                 : static_cast<RRefType*>(type)->referenced;
      if (!type || type->kind != NodeKind::NamedType || depth > 8)
        return nullptr;
      Decl* d = static_cast<NamedType*>(type)->resolved;
      if (d && d->kind == NodeKind::UsingAliasDecl)
        return fmtClassOf(static_cast<UsingAliasDecl*>(d)->type, depth + 1);
      if (d && d->kind == NodeKind::VariableDecl && (d->flags & DF_Typedef))
        return fmtClassOf(static_cast<VariableDecl*>(d)->type, depth + 1);
      return d && d->kind == NodeKind::ClassDecl ? static_cast<ClassDecl*>(d) : nullptr;
    }
    // A class's data member named symbol, its bases' too: its declared type; or, function, the return type of its
    // member functions of that name where they all return the same type.
    Type* fmtMemberOf(ClassDecl* c, uint32_t symbol, bool function, int depth = 0)
    {
      if (!c || depth > 8)
        return nullptr;
      Type* found = nullptr;
      int functions = 0;
      for (Decl* m : c->members)
        if (!function && m->kind == NodeKind::VariableDecl && !(m->flags & DF_Typedef) && static_cast<VariableDecl*>(m)->name.parts.size() == 1 &&
            static_cast<VariableDecl*>(m)->name.parts[0].symbol == symbol)
          return static_cast<VariableDecl*>(m)->type;
        else if (function && m->kind == NodeKind::FunctionDecl && static_cast<FunctionDecl*>(m)->name.parts.size() == 1 &&
                 static_cast<FunctionDecl*>(m)->name.parts[0].symbol == symbol && static_cast<FunctionDecl*>(m)->returnType)
        {
          Type* r = static_cast<FunctionDecl*>(m)->returnType;
          std::string a, b;
          if (functions++ && (fmtKindOfType(found, a) != fmtKindOfType(r, b) || a != b))
            return nullptr;
          found = r;
        }
      if (found)
        return found;
      for (const ClassDecl::Base& base : c->bases)
        if (Type* t = fmtMemberOf(fmtClassOf(base.type), symbol, function, depth + 1))
          return t;
      return nullptr;
    }
    // The type of a member the parse left unresolved (`news.type`, `v->owner`, `this->index`, `c->GetName()`): by the
    // class of its object's declared type (owner's for `this`).
    Type* fmtMemberType(MemberExpr* m, bool function, Decl* owner)
    {
      if (m->member.parts.size() != 1 || m->member.parts[0].symbol == UINT32_MAX || m->member.parts[0].special || m->member.parts[0].hasTemplateArgs)
        return nullptr;
      Expr* base = m->base;
      while (base && base->kind == NodeKind::ParenExpr)
        base = static_cast<ParenExpr*>(base)->inner;
      if (!base)
        return nullptr;
      ClassDecl* c = nullptr;
      if (base->kind == NodeKind::ThisExpr)
        c = owner && owner->kind == NodeKind::ClassDecl ? static_cast<ClassDecl*>(owner) : nullptr;
      else
      {
        Type* type = fmtTypeOf(base, owner);
        while (type && (type->kind == NodeKind::ConstType || type->kind == NodeKind::LRefType || type->kind == NodeKind::RRefType))
          type = type->kind == NodeKind::ConstType ? static_cast<ConstType*>(type)->inner
               : type->kind == NodeKind::LRefType  ? static_cast<LRefType*>(type)->referenced
                                                   : static_cast<RRefType*>(type)->referenced;
        if (m->op == P::Arrow)
          type = type && type->kind == NodeKind::PointerType ? static_cast<PointerType*>(type)->pointee : nullptr;
        else if (m->op != P::Dot)
          return nullptr;
        c = fmtClassOf(type);
      }
      return fmtMemberOf(c, m->member.parts[0].symbol, function);
    }
    // An expression's declared type, as plainTypeOf, and a member's or a member call's the parse left unresolved (a
    // member named bare, `num_steps`, owner's).
    Type* fmtTypeOf(Expr* e, Decl* owner, int depth = 0)
    {
      while (e && e->kind == NodeKind::ParenExpr)
        e = static_cast<ParenExpr*>(e)->inner;
      if (!e || depth > 8)
        return nullptr;
      if (Type* type = plainTypeOf(e))
        return type;
      if (e->kind == NodeKind::NameExpr && !static_cast<NameExpr*>(e)->resolved && owner && owner->kind == NodeKind::ClassDecl)
      {
        const QualifiedName& name = static_cast<NameExpr*>(e)->name;
        if (name.parts.size() == 1 && !name.global && name.parts[0].symbol != UINT32_MAX && !name.parts[0].special)
          return fmtMemberOf(static_cast<ClassDecl*>(owner), name.parts[0].symbol, false);
      }
      if (e->kind == NodeKind::MemberExpr && !static_cast<MemberExpr*>(e)->resolved)
        return fmtMemberType(static_cast<MemberExpr*>(e), false, owner);
      if (e->kind == NodeKind::CallExpr && static_cast<CallExpr*>(e)->callee->kind == NodeKind::MemberExpr &&
          !static_cast<MemberExpr*>(static_cast<CallExpr*>(e)->callee)->resolved)
        return fmtMemberType(static_cast<MemberExpr*>(static_cast<CallExpr*>(e)->callee), true, owner);
      return nullptr;
    }
    FmtKind fmtKindOf(Expr* e, Decl* owner, std::string& underlying)
    {
      while (e && e->kind == NodeKind::ParenExpr)
        e = static_cast<ParenExpr*>(e)->inner;
      if (!e)
        return FmtKind::Unknown;
      if (e->kind == NodeKind::LiteralExpr)
      {
        auto* literal = static_cast<LiteralExpr*>(e);
        if (literal->literalKind == TokenKind::String)
          return FmtKind::Text;
        if (literal->literalKind == TokenKind::Keyword)
          return literal->keyword == Kw::true_ || literal->keyword == Kw::false_ ? FmtKind::Bool : FmtKind::Unknown;
        return fmtKindOfLiteral(std::string(spelling(literal->token)));
      }
      if (e->kind == NodeKind::ConditionalExpr && static_cast<ConditionalExpr*>(e)->then)
      {
        auto* conditional = static_cast<ConditionalExpr*>(e);
        std::string a, b;
        FmtKind then = fmtKindOf(conditional->then, owner, a), otherwise = fmtKindOf(conditional->else_, owner, b);
        if (then == otherwise && a == b && (then == FmtKind::Text || then == FmtKind::Char || then == FmtKind::Bool))
          return then;
        return FmtKind::Unknown;
      }
      return fmtKindOfType(fmtTypeOf(e, owner), underlying);
    }
    // A literal's kind by its spelling (a macro expansion's text, where there are no expressions): a number's, a
    // character's, a string's; Unknown for anything else.
    static FmtKind fmtKindOfLiteral(const std::string& text)
    {
      if (text.empty())
        return FmtKind::Unknown;
      if (text.front() == '"' || (text.size() > 1 && text[0] == 'R' && text[1] == '"'))
        return text.back() == '"' ? FmtKind::Text : FmtKind::Unknown;
      if (text.front() == '\'')
        return text.size() >= 3 && text.back() == '\'' ? FmtKind::Char : FmtKind::Unknown;
      if (text == "true" || text == "false")
        return FmtKind::Bool;
      if (!isdigit((unsigned char)text[0]))
        return FmtKind::Unknown;
      for (char c : text)
        if (!isalnum((unsigned char)c) && c != '.' && c != '\'' && c != '+' && c != '-')
          return FmtKind::Unknown;
      bool hex = text.size() > 1 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
      if (!hex && (text.find('.') != std::string::npos || text.find_first_of("eE") != std::string::npos))
        return FmtKind::Floating;
      std::string suffix;
      for (size_t k = text.size(); k > 0 && isalpha((unsigned char)text[k - 1]) && !(hex && isxdigit((unsigned char)text[k - 1])); --k)
        suffix.insert(suffix.begin(), char(tolower((unsigned char)text[k - 1])));
      return suffix.find('u') != std::string::npos ? FmtKind::Unsigned : FmtKind::Signed;
    }
    // The fields a rewrite writes otherwise than {fmt} did, each kind counted in the conversion report.
    struct FmtFieldCounts
    {
      int unknown = 0, bits = 0, enumerations = 0, floating = 0;

      void note(const FmtField& f, FmtKind kind)
      {
        unknown += kind == FmtKind::Unknown && (!f.type || f.type == 'd');
        bits += (f.type == 'x' || f.type == 'X' || f.type == 'o') && (kind == FmtKind::Signed || kind == FmtKind::Unknown);
        enumerations += kind == FmtKind::Enumeration;
        floating += kind == FmtKind::Floating && !f.type && f.precision < 0 && f.precisionArg == SIZE_MAX;
      }
    };
    void countFmtFields(const FmtFieldCounts& fields)
    {
      if (fields.unknown)
        counts.add("fmt {} of a value whose type the converter does not know written as it is (an enumeration's name where fmt wrote its number)",
                   fields.unknown);
      if (fields.bits)
        counts.add("fmt {:x} of a signed value or one of unknown type written hex(x) (a negative one's bits, where fmt wrote -ff)", fields.bits);
      if (fields.enumerations)
        counts.add("fmt fields of an enumeration written its number, as OpenTTD's formatter does (u8(x))", fields.enumerations);
      if (fields.floating)
        counts.add("fmt {} of a floating value written as it is (the library's shortest text, positional to 1e16, where fmt chose the shorter form)",
                   fields.floating);
    }
    // The piece that writes a field's argument as {fmt} did: its text, with \x01 where the value goes, \x02 the width
    // argument's and \x03 the precision argument's; prefix a literal piece before it (`{:#x}`'s 0x). False where no
    // piece writes it (unsupported names it).
    static bool fmtPiece(const FmtField& f, FmtKind kind, const std::string& underlying, std::string& piece, std::string& prefix,
                         std::string& unsupported)
    {
      std::string value = "\x01";
      std::string width = f.widthArg != SIZE_MAX ? std::string("\x02") : f.width >= 0 ? std::to_string(f.width) : std::string();
      std::string precision = f.precisionArg != SIZE_MAX ? std::string("\x03") : f.precision >= 0 ? std::to_string(f.precision) : std::string();
      if (kind == FmtKind::Enumeration)
      {
        value = underlying + "(" + value + ")";
        kind = underlying[0] == 'u' || underlying == "size_t" ? FmtKind::Unsigned : FmtKind::Signed;
      }
      // (a class's text is its appendTo's, whose alignment fmt's formatter for it chose: unknown here)
      bool known = kind != FmtKind::Unknown && kind != FmtKind::Class;
      // (fmt takes the 0 option on a number only: a value of unknown type with it is one)
      bool number = kind == FmtKind::Signed || kind == FmtKind::Unsigned || kind == FmtKind::Floating || (!known && f.zero && !f.align);
      std::string type = f.type ? std::string("{:") + f.type + "}" : std::string();
      switch (f.type)
      {
        case 0:
          if (!precision.empty())
          {
            // (a floating value's precision is %g's; a text's cuts it, which no piece does)
            if (kind != FmtKind::Floating)
            {
              unsupported = known ? "a precision on a value that is no floating one" : "a precision on a value of unknown type";
              return false;
            }
            value = "std::significant(" + value + ", " + precision + ")";
          }
          break;
        case 'd':
          if (kind == FmtKind::Bool || kind == FmtKind::Char || kind == FmtKind::Floating || kind == FmtKind::Text)
          {
            unsupported = "{:d} of a value that is no integer";
            return false;
          }
          number = true, known = true;
          break;
        case 'x':
        case 'X':
        case 'o':
        {
          if (known && kind != FmtKind::Signed && kind != FmtKind::Unsigned)
          {
            unsupported = type + " of a value that is no integer";
            return false;
          }
          if (f.alternate && f.type == 'o')
          {
            unsupported = "{:#o}";
            return false;
          }
          value = (f.type == 'x' ? "std::hex(" : f.type == 'X' ? "std::hexUpper(" : "std::octal(") + value;
          // (zeros before the digits: the digits' count, the width less a 0x before them; with an alignment fmt
          // ignores the 0)
          if (f.zero && !f.align && !width.empty())
          {
            value += ", " + (f.alternate ? (f.width >= 0 ? std::to_string(std::max(f.width - 2, 0)) : width + " - 2") : width);
            width.clear();
          }
          value += ")";
          if (f.alternate)
            prefix = f.type == 'x' ? "0x" : "0X";
          number = true, known = true;
          break;
        }
        case 'c':
          if (kind == FmtKind::Text || kind == FmtKind::Floating || kind == FmtKind::Bool || !precision.empty() || !width.empty())
          {
            unsupported = "{:c} of a value that is no integer or character, or with a width";
            return false;
          }
          if (kind != FmtKind::Char)
            value = "char(" + value + ")";
          number = false, known = true;
          break;
        case 's':
          if (!precision.empty())
          {
            unsupported = "a text's precision";
            return false;
          }
          if (known && kind != FmtKind::Text && kind != FmtKind::Bool)
          {
            unsupported = "{:s} of a value that is no text";
            return false;
          }
          number = false, known = true;
          break;
        case 'f':
        case 'e':
        case 'g':
        {
          if (known && kind != FmtKind::Floating)
          {
            unsupported = type + " of a value that is no floating one";
            return false;
          }
          std::string digits = precision.empty() ? std::string("6") : precision == "0" && f.type == 'g' ? std::string("1") : precision;
          value = (f.type == 'f' ? "std::fixed(" : f.type == 'e' ? "std::scientific(" : "std::significant(") + value + ", " + digits + ")";
          number = true, known = true;
          break;
        }
        default: unsupported = type; return false;
      }
      if (f.sign == ' ' || (f.sign == '+' && !number))
      {
        unsupported = f.sign == ' ' ? "the space sign option" : "the + sign option on a value that is no number";
        return false;
      }
      if (f.sign == '+')
        value = "std::withSign(" + value + ")";
      if (f.alternate && f.type != 'x' && f.type != 'X')
      {
        unsupported = "the # option" + (type.empty() ? std::string() : " with " + type);
        return false;
      }
      if (!width.empty())
      {
        if (f.align == '^')
        {
          unsupported = "a centered field";
          return false;
        }
        if (!prefix.empty())
        {
          unsupported = "a width around a 0x";
          return false;
        }
        // (`0`: zeros after the sign, numbers only; no alignment: a number to the right, anything else to the left)
        bool zeros = f.zero && !f.align;
        if (zeros || (!f.align && !known))
        {
          if (!number)
          {
            unsupported = zeros ? "the 0 option on a value that is no number" : "a width on a value of unknown type";
            return false;
          }
        }
        std::string fill;
        if (f.fill != ' ')
          fill = std::string(", '") + (f.fill == '\'' ? "\\'" : std::string(1, f.fill)) + "'";
        if (zeros)
          value = "std::zeroPadded(" + value + ", " + width + ")";
        else if (f.align == '<' || (!f.align && !number))
          value = "std::alignLeft(" + value + ", " + width + fill + ")";
        else
          value = "std::alignRight(" + value + ", " + width + fill + ")";
      }
      piece = value;
      return true;
    }
    // Whether an argument's text may be read twice, by two fields: a name, a member of one, a literal, `this`, a cast
    // of one (`(TileIndex)tile`); no call, index, assignment or increment.
    static bool fmtRereadable(const std::string& text)
    {
      if (text.empty())
        return false;
      if (fmtKindOfLiteral(text) != FmtKind::Unknown)
        return true;
      for (size_t k = 0; k < text.size(); ++k)
      {
        char c = text[k];
        if (isIdentChar(c) || c == '.' || c == ' ' || c == ')' || c == '*' || (c == ':' && k + 1 < text.size() && text[k + 1] == ':') ||
            (c == ':' && k > 0 && text[k - 1] == ':'))
          continue;
        if (c == '-' && k + 1 < text.size() && text[k + 1] == '>')
        {
          ++k;
          continue;
        }
        // (a parenthesis that groups or casts, not a call's)
        size_t before = k == 0 ? std::string::npos : text.find_last_not_of(' ', k - 1);
        if (c == '(' && (before == std::string::npos || !(isIdentChar(text[before]) || text[before] == ')' || text[before] == ']')))
          continue;
        return false;
      }
      return true;
    }
    // A field's pieces put together: the literal before it, its prefix, the piece with its arguments' texts.
    // Text-level: the arguments are their texts (a macro's expansion).
    static std::string fmtFill(const std::string& piece, const std::vector<std::string>& texts, const FmtField& f)
    {
      std::string out;
      for (char c : piece)
        if (c == '\x01')
          out += texts[f.arg];
        else if (c == '\x02')
          out += texts[f.widthArg];
        else if (c == '\x03')
          out += texts[f.precisionArg];
        else
          out += c;
      return out;
    }
    // The literals of a format's text (a macro's expansion): its raw text, and whether it is raw literals of one
    // delimiter; false for anything else (a name, a call: chosen at run time).
    static bool fmtLiteralText(const std::string& f, std::string& raw, std::string& rawDelimiter, int& rawLiterals)
    {
      raw.clear();
      rawDelimiter.clear();
      rawLiterals = 0;
      bool any = false;
      for (size_t q = 0; q < f.size();)
      {
        if (isspace((unsigned char)f[q]))
        {
          ++q;
          continue;
        }
        if (f[q] == 'R' && q + 1 < f.size() && f[q + 1] == '"')
        {
          size_t o = f.find('(', q + 2);
          std::string delimiter = o == std::string::npos ? std::string() : f.substr(q + 2, o - q - 2);
          size_t close = o == std::string::npos ? o : f.find(")" + delimiter + "\"", o);
          if (close == std::string::npos || (rawLiterals == 0 && any) || (rawLiterals > 0 && delimiter != rawDelimiter))
            return false;
          rawDelimiter = delimiter;
          raw += f.substr(o + 1, close - o - 1);
          q = close + delimiter.size() + 2;
          ++rawLiterals;
          any = true;
          continue;
        }
        if (f[q] != '"' || rawLiterals > 0)
          return false;
        size_t e = q + 1;
        while (e < f.size() && f[e] != '"')
          e += f[e] == '\\' ? 2 : 1;
        if (e >= f.size())
          return false;
        raw += f.substr(q + 1, e - q - 1);
        q = e + 1;
        any = true;
      }
      return any;
    }
    // FMT_STRING(x)'s x, where the text is that call; the text itself otherwise.
    static std::string withoutFmtString(const std::string& text)
    {
      if (text.compare(0, 10, "FMT_STRING") != 0)
        return text;
      size_t open = text.find_first_not_of(" \t", 10);
      if (open == std::string::npos || text[open] != '(' || closingParen(text, open) != text.size() - 1)
        return text;
      std::string inner = text.substr(open + 1, text.size() - open - 2);
      size_t b = inner.find_first_not_of(" \t\r\n"), e = inner.find_last_not_of(" \t\r\n");
      return b == std::string::npos ? std::string() : inner.substr(b, e - b + 1);
    }
    // The arguments of the macro use being expanded, by their written text: what each is, for an expansion's
    // {fmt} call (rewriteFmtText), from the parse of the use (macroArgumentExprs).
    std::map<std::string, std::pair<Expr*, Decl*>> fmtMacroArguments;
    // a macro-like call's argument, by its first token's offset, and the class its code is in
    std::unordered_map<uint32_t, std::pair<Expr*, Decl*>> macroArgumentExprs;
    void noteMacroArguments(CallExpr* call, Decl* owner)
    {
      if (call->callee->kind != NodeKind::NameExpr || static_cast<NameExpr*>(call->callee)->resolved)
        return;
      for (Expr* arg : call->args)
        if (uint32_t first = arg ? cFirstToken(arg) : UINT32_MAX; first < toks.size())
          macroArgumentExprs[toks[first].offset] = {arg, owner};
    }
    // Sets fmtMacroArguments for a use's arguments, [begin, end) offsets and their rewritten texts.
    void noteFmtMacroArguments(const std::vector<std::pair<uint32_t, uint32_t>>& ranges, const std::vector<std::string>& texts)
    {
      fmtMacroArguments.clear();
      for (size_t k = 0; k < ranges.size() && k < texts.size(); ++k)
      {
        auto found = macroArgumentExprs.find(ranges[k].first);
        if (found == macroArgumentExprs.end())
          continue;
        const std::string& t = texts[k];
        size_t b = t.find_first_not_of(" \t\r\n"), e = t.find_last_not_of(" \t\r\n");
        if (b != std::string::npos)
          fmtMacroArguments[t.substr(b, e - b + 1)] = found->second;
      }
    }
    // The rewrite in a macro's expansion (OpenTTD's Debug: `DebugPrint(facility, severity, fmt::format(
    // FMT_STRING("..."), ...))`), where there are no expressions: each argument's kind by its literal, or by the
    // use's argument of that text (fmtMacroArguments).
    std::string rewriteFmtText(const std::string& t, int depth = 0)
    {
      if (in.c || depth > 8 || t.find("fmt::") == std::string::npos)
        return t;
      // a literal's end from its opening quote (raw ones too)
      auto literalEnd = [&](size_t q) -> size_t
      {
        if (t[q] == 'R')
          return q + 1 < t.size() ? rawStringEnd(t, q + 1) : std::string::npos;
        size_t e = q + 1;
        while (e < t.size() && t[e] != t[q])
          e += t[e] == '\\' ? 2 : 1;
        return e < t.size() ? e + 1 : std::string::npos;
      };
      std::string out;
      for (size_t i = 0; i < t.size();)
      {
        char c = t[i];
        if (c == '"' || (c == '\'' && !isDigitSeparator(t, i)) || (c == 'R' && i + 1 < t.size() && t[i + 1] == '"' && !(i > 0 && isIdentChar(t[i - 1]))))
        {
          size_t e = literalEnd(i);
          if (e == std::string::npos)
            return t;
          out += t.substr(i, e - i);
          i = e;
          continue;
        }
        bool start = t.compare(i, 5, "fmt::") == 0 && !(i > 0 && (isIdentChar(t[i - 1]) || t[i - 1] == ':' || t[i - 1] == '.' || t[i - 1] == '>'));
        std::string word;
        if (start)
        {
          size_t j = i + 5;
          while (j < t.size() && isIdentChar(t[j]))
            ++j;
          word = t.substr(i + 5, j - i - 5);
        }
        size_t open = start ? i + 5 + word.size() : 0;
        while (start && open < t.size() && t[open] == ' ')
          ++open;
        if (!start || (word != "format" && word != "print") || open >= t.size() || t[open] != '(')
        {
          out += c;
          ++i;
          continue;
        }
        size_t close = closingParen(t, open);
        if (close == std::string::npos)
          return t;
        // the arguments, at depth 0 of the call, each rewritten inside first
        std::vector<std::string> texts;
        size_t argStart = open + 1;
        int nest = 0;
        for (size_t k = open + 1; k < close; ++k)
        {
          char d = t[k];
          if (d == '"' || (d == '\'' && !isDigitSeparator(t, k)) || (d == 'R' && k + 1 < t.size() && t[k + 1] == '"' && !isIdentChar(t[k - 1])))
          {
            size_t e = literalEnd(k);
            if (e == std::string::npos || e > close)
              return t;
            k = e - 1;
          }
          else if (d == '(' || d == '[' || d == '{')
            ++nest;
          else if (d == ')' || d == ']' || d == '}')
            --nest;
          else if (d == ',' && nest == 0)
          {
            texts.push_back(t.substr(argStart, k - argStart));
            argStart = k + 1;
          }
        }
        texts.push_back(t.substr(argStart, close - argStart));
        for (std::string& a : texts)
        {
          size_t b = a.find_first_not_of(" \t\r\n"), e = a.find_last_not_of(" \t\r\n");
          a = b == std::string::npos ? std::string() : rewriteFmtText(a.substr(b, e - b + 1), depth + 1);
        }
        std::string rewritten = rewriteFmtCallText(word, texts, out, t, close);
        if (rewritten.empty())
        {
          rewritten = "fmt::" + word + "(";
          for (size_t a = 0; a < texts.size(); ++a)
            rewritten += (a ? ", " : "") + texts[a];
          rewritten += ")";
        }
        out += rewritten;
        i = close + 1;
      }
      return out;
    }
    // One call's rewrite in an expansion's text ("" when it stays): word is format or print, texts its arguments.
    std::string rewriteFmtCallText(const std::string& word, const std::vector<std::string>& texts, const std::string& before, const std::string& t,
                                   size_t close)
    {
      // (print's stream, before its format: `fmt::print(stderr, "...")`)
      size_t formatIndex = word == "print" && texts.size() >= 2 && fmtKindOfLiteral(withoutFmtString(texts[0])) != FmtKind::Text ? 1 : 0;
      if (texts.empty() || texts[formatIndex].empty())
        return std::string();
      if (word == "print")
      {
        // (print returns nothing: only a statement's, after `;`, `{`, `}`, `)` or `:` and before `;`)
        size_t last = before.find_last_not_of(" \t\r\n"), after = t.find_first_not_of(" \t", close + 1);
        if (!((last == std::string::npos || strchr(";{}):", before[last])) && after != std::string::npos && t[after] == ';'))
        {
          counts.add("fmt::print calls in macro expansions left as they are (no statement)");
          return std::string();
        }
      }
      std::string raw, rawDelimiter;
      int rawLiterals = 0;
      if (!fmtLiteralText(withoutFmtString(texts[formatIndex]), raw, rawDelimiter, rawLiterals))
      {
        counts.add("fmt calls in macro expansions left as they are (a format chosen at run time)");
        return std::string();
      }
      std::vector<std::string> segments;
      std::vector<FmtField> fields;
      size_t arguments = 0;
      std::string unsupported;
      std::vector<std::string> values(texts.begin() + formatIndex + 1, texts.end());
      if (!splitFmtFormat(raw, rawLiterals > 0, segments, fields, arguments, unsupported))
      {
        counts.add("fmt calls in macro expansions left as they are (" + unsupported + ")");
        return std::string();
      }
      if (arguments != values.size())
      {
        counts.add("fmt calls in macro expansions left as they are (arguments not as many as the fields read)");
        return std::string();
      }
      // (an argument read twice is one whose text may be: `TILE: {0} (0x{0:x})`; none is left unread, as its
      // evaluation would go with it)
      std::vector<int> reads(values.size(), 0);
      for (const FmtField& f : fields)
      {
        ++reads[f.arg];
        if (f.widthArg != SIZE_MAX)
          ++reads[f.widthArg];
        if (f.precisionArg != SIZE_MAX)
          ++reads[f.precisionArg];
      }
      for (size_t a = 0; a < values.size(); ++a)
        if (reads[a] == 0 || (reads[a] > 1 && !fmtRereadable(values[a])))
        {
          counts.add(reads[a] == 0 ? "fmt calls in macro expansions left as they are (an argument no field reads)"
                                    : "fmt calls in macro expansions left as they are (an argument two fields read, which is no name)");
          return std::string();
        }
      auto literal = [&](const std::string& x)
      { return rawLiterals > 0 ? "R\"" + rawDelimiter + "(" + x + ")" + rawDelimiter + "\"" : "\"" + x + "\""; };
      std::vector<std::string> pieces;
      FmtFieldCounts fieldCounts;
      for (size_t n = 0; n < fields.size(); ++n)
      {
        const FmtField& f = fields[n];
        std::string underlying;
        FmtKind kind = fmtKindOfLiteral(values[f.arg]);
        if (kind == FmtKind::Unknown)
          if (auto found = fmtMacroArguments.find(values[f.arg]); found != fmtMacroArguments.end())
            kind = fmtKindOf(found->second.first, found->second.second, underlying);
        std::string piece, prefix;
        if (!fmtPiece(f, kind, underlying, piece, prefix, unsupported))
        {
          counts.add("fmt calls in macro expansions left as they are (" + unsupported + ")");
          return std::string();
        }
        fieldCounts.note(f, kind);
        if (!segments[n].empty() || !prefix.empty())
          pieces.push_back(literal(segments[n] + prefix));
        pieces.push_back(fmtFill(piece, values, f));
      }
      if (!segments.back().empty() || pieces.empty())
        pieces.push_back(literal(segments.back()));
      std::string rewritten = word == "format" ? "std::toString(" : "std::print(";
      if (formatIndex == 1)
        rewritten += texts[0] + ", ";
      for (size_t n = 0; n < pieces.size(); ++n)
        rewritten += (n ? ", " : "") + pieces[n];
      rewritten += ")";
      counts.add(word == "format" ? "fmt::format calls in macro expansions written toString(pieces)" : "fmt::print statements in macro expansions written print(pieces)");
      countFmtFields(fieldCounts);
      return rewritten;
    }
    // The rewrite of a call in code: `fmt::format(...)`, `fmt::print(...)`. The arguments stay where they are, so
    // that the rewrites inside them stand (this->, renames): the format and the commas become the literals and the
    // pieces' openings and closings. A field that reads its argument out of order, or twice, leaves the call.
    bool rewriteFmtCall(CallExpr* call, Decl* owner)
    {
      if (in.c || call->args.empty() || call->callee->kind != NodeKind::NameExpr)
        return false;
      auto* callee = static_cast<NameExpr*>(call->callee);
      const QualifiedName& name = callee->name;
      if (callee->resolved || name.parts.size() != 2 || name.global || name.parts[0].symbol == UINT32_MAX || name.parts[1].symbol == UINT32_MAX ||
          symbols.name(name.parts[0].symbol) != "fmt")
        return false;
      std::string_view word = symbols.name(name.parts[1].symbol);
      if (word != "format" && word != "print")
        return false;
      // the format: a literal, or FMT_STRING of one; print's after its stream
      auto literalOf = [&](Expr* e) -> Expr*
      {
        if (e && e->kind == NodeKind::CallExpr && static_cast<CallExpr*>(e)->args.size() == 1 && static_cast<CallExpr*>(e)->callee->kind == NodeKind::NameExpr)
        {
          auto* macro = static_cast<NameExpr*>(static_cast<CallExpr*>(e)->callee);
          if (!macro->resolved && macro->name.parts.size() == 1 && macro->name.parts[0].symbol != UINT32_MAX &&
              symbols.name(macro->name.parts[0].symbol) == "FMT_STRING")
            e = static_cast<CallExpr*>(e)->args[0];
        }
        return e && e->kind == NodeKind::LiteralExpr && static_cast<LiteralExpr*>(e)->literalKind == TokenKind::String ? e : nullptr;
      };
      size_t formatIndex = word == "print" && call->args.size() >= 2 && !literalOf(call->args[0]) ? 1 : 0;
      Expr* format = call->args[formatIndex];
      Expr* literal = literalOf(format);
      if (!literal)
      {
        counts.add("fmt calls left as they are (a format chosen at run time)");
        return false;
      }
      // the raw text of the format's literals
      std::string raw, rawDelimiter;
      int rawLiterals = 0;
      uint32_t last = literal->token;
      {
        std::string written;
        for (; last < toks.size() && toks[last].getKind() == TokenKind::String; ++last)
          written += std::string(spelling(last)) + " ";
        --last;
        if (!fmtLiteralText(written, raw, rawDelimiter, rawLiterals))
        {
          counts.add("fmt calls left as they are (literals the rewrite does not read)");
          return false;
        }
      }
      uint32_t formatFirst = cFirstToken(format), formatLast = last;
      if (format != literal)
      {
        // (FMT_STRING's closing parenthesis)
        formatLast = last + 1;
        if (formatLast >= toks.size() || !toks[formatLast].is(P::RParen))
          return false;
      }
      std::vector<std::string> segments;
      std::vector<FmtField> fields;
      size_t arguments = 0;
      std::string unsupported;
      if (!splitFmtFormat(raw, rawLiterals > 0, segments, fields, arguments, unsupported))
      {
        counts.add("fmt calls left as they are (" + unsupported + ")");
        return false;
      }
      std::vector<std::pair<uint32_t, uint32_t>> ranges =
        formatLast + 1 < toks.size() && toks[formatLast + 1].is(P::Comma) ? argumentRanges(formatLast + 2) : std::vector<std::pair<uint32_t, uint32_t>>();
      size_t values = call->args.size() - formatIndex - 1;
      if (ranges.size() != values || arguments != values)
      {
        counts.add("fmt calls left as they are (arguments not as many as the fields read)");
        return false;
      }
      if (word == "print")
      {
        // (a statement: print returns nothing)
        uint32_t first = firstTokenOf(call->callee), closeParen = ranges.empty() ? formatLast + 1 : ranges.back().second;
        if (first == 0 || !(toks[first - 1].is(P::Semi) || toks[first - 1].is(P::LBrace) || toks[first - 1].is(P::RBrace) || toks[first - 1].is(P::RParen) ||
                            toks[first - 1].is(Kw::else_) || toks[first - 1].is(P::Colon)) ||
            !(closeParen < toks.size() && toks[closeParen].is(P::RParen) && closeParen + 1 < toks.size() && toks[closeParen + 1].is(P::Semi)))
        {
          counts.add("fmt::print calls left as they are (no statement)");
          return false;
        }
      }
      auto literalText = [&](const std::string& s) { return rawLiterals > 0 ? "R\"" + rawDelimiter + "(" + s + ")" + rawDelimiter + "\"" : "\"" + s + "\""; };
      // The pieces as one text with the arguments' places marked (\x01 + the argument's index), which must come in
      // the arguments' order, each once.
      std::string all;
      std::vector<size_t> order;
      FmtFieldCounts fieldCounts;
      for (size_t n = 0; n < fields.size(); ++n)
      {
        const FmtField& f = fields[n];
        std::string underlying;
        Expr* argument = call->args[formatIndex + 1 + f.arg];
        FmtKind kind = fmtKindOf(argument, owner, underlying);
        std::string piece, prefix;
        if (!fmtPiece(f, kind, underlying, piece, prefix, unsupported))
        {
          counts.add("fmt calls left as they are (" + unsupported + ")");
          return false;
        }
        fieldCounts.note(f, kind);
        if (!segments[n].empty() || !prefix.empty())
          all += (all.empty() ? "" : ", ") + literalText(segments[n] + prefix);
        all += all.empty() ? "" : ", ";
        for (char c : piece)
          if (c == '\x01' || c == '\x02' || c == '\x03')
          {
            order.push_back(c == '\x01' ? f.arg : c == '\x02' ? f.widthArg : f.precisionArg);
            all += '\x01';
          }
          else
            all += c;
      }
      if (!segments.back().empty() || fields.empty())
        all += (all.empty() ? "" : ", ") + literalText(segments.back());
      for (size_t k = 0; k < order.size(); ++k)
        if (order[k] != k)
        {
          counts.add("fmt calls left as they are (fields that read their arguments out of order, or twice)");
          return false;
        }
      if (order.size() != values)
        return false;
      // the callee, then the format with the first piece's opening, each comma with the text between two arguments,
      // the closing after the last
      uint32_t calleeFirst = firstTokenOf(call->callee), calleeLast = calleeFirst;
      while (calleeLast + 1 < toks.size() && !toks[calleeLast + 1].is(P::LParen))
        ++calleeLast;
      replace(toks[calleeFirst].offset, endOffset(calleeLast) - toks[calleeFirst].offset, word == "format" ? "std::toString" : "std::print");
      std::vector<std::string> between;
      for (size_t at = 0;;)
      {
        size_t mark = all.find('\x01', at);
        between.push_back(all.substr(at, mark == std::string::npos ? std::string::npos : mark - at));
        if (mark == std::string::npos)
          break;
        at = mark + 1;
      }
      uint32_t formatStart = toks[formatFirst].offset;
      if (values == 0)
        replace(formatStart, endOffset(formatLast) - formatStart, between[0]);
      else
      {
        replace(formatStart, toks[ranges[0].first].offset - formatStart, between[0]);
        for (size_t k = 1; k < values; ++k)
        {
          uint32_t comma = toks[ranges[k - 1].second].offset;
          replace(comma, toks[ranges[k].first].offset - comma, between[k]);
        }
        // (before the call's `)`, which a macro's rewrite may replace; then into its text)
        if (!between[values].empty())
        {
          uint32_t at = endOffset(ranges[values - 1].second - 1), paren = toks[ranges[values - 1].second].offset;
          Edit* parenRewrite = nullptr;
          for (Edit& e : edits)
            if (e.offset == paren && e.length > 0)
              parenRewrite = &e;
          if (parenRewrite && at == paren)
            parenRewrite->text = between[values] + parenRewrite->text;
          else
            backEdits.push_back({at, 0, between[values]});
        }
      }
      counts.add(word == "format" ? "fmt::format calls written toString(pieces)" : "fmt::print statements written print(pieces)");
      countFmtFields(fieldCounts);
      return true;
    }
