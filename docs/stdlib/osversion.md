# The system's version

Whether the system a program runs on is a version or later: what code for Apple's systems asks before it
uses something an older system has not got (C's, C++'s and Objective-C's `__builtin_available(macOS 10.15, *)`
and `@available`, which convert to it).

## osAtLeast

- `osAtLeast(MacOS version)`: true where the program runs on macOS of that version or a later one, and
  true on every other system. A system the check does not name has nothing to wait for, as C's `*` says.
- `MacOS` is a struct of `major`, `minor` and `patch` (i32, 0 when left out): `std::MacOS(10, 15)`,
  `std::MacOS(11)`, `std::MacOS(10, 15, 4)`.

```kpp
if (std::osAtLeast(std::MacOS(10, 15)))
  capabilities.supportsCounters = true;
```

On a Mac it is the check clang's `__builtin_available` makes (compiler-rt's `__isPlatformVersionAtLeast`,
which the link's clang brings): the system is asked once. In a build for another system it is the
constant `true`. It says nothing of the version the program was built for: a build whose oldest macOS
is already 11 still asks.

Not yet: iOS (`std::IOS(13)` as a second argument, with the iOS target), and a warning for something used
without a check, which clang gives from its headers' availability annotations.
