# The system's version

Whether the system a program runs on is a version or later: what code for Apple's systems asks before it
uses something an older system has not got (C's, C++'s and Objective-C's `__builtin_available(macOS 10.15, *)`
and `@available`, which convert to it).

## osAtLeast

- `osAtLeast(MacOS version)`: true where the program runs on macOS of that version or a later one, and
  true on every other system. A system the check does not name has nothing to wait for, as C's `*` says.
- `MacOS` is a struct of `major`, `minor` and `patch` (i32, 0 when left out): `std::MacOS(10, 15)`,
  `std::MacOS(11)`, `std::MacOS(10, 15, 4)`.
- `osAtLeast(IOS version)`: the same for iOS (in its simulator too), with `IOS` a struct of the same three.
- `osAtLeast(MacOS mac, IOS ios)`: macOS's version on macOS, iOS's on iOS, true on every other system:
  C's `__builtin_available(macOS 10.15, iOS 13, *)`.

```kpp
if (std::osAtLeast(std::MacOS(10, 15)))
  capabilities.supportsCounters = true;
```

On macOS and iOS it asks the system as clang's `__builtin_available` does in the end: libSystem's
`_availability_version_check`, which is there from macOS 10.15 and iOS 13, so on every system kpp builds
for. kpp calls it itself, not compiler-rt's `__isPlatformVersionAtLeast` in between, which an LLVM toolchain
brings for macOS and not for iOS. In a build for another system it is the
constant `true`. It says nothing of the version the program was built for: a build whose oldest macOS
is already 11 still asks.

Not yet: a warning for something used without a check, which clang gives from its headers' availability
annotations.
