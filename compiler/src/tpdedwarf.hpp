#pragma once
// The debug information of a module TPDE compiles (backend.cpp, KPP_BACKEND=tpde). TPDE writes code, unwind tables and
// exception tables, and no DWARF: this writes it into TPDE's object from the module's metadata, as LLVM's back end writes
// it for a debug build. A compile unit (DWARF 5) holds each function TPDE compiled, with its parameters and locals in their
// lexical blocks (where TPDE placed each alloca in the frame), the module's global variables, and the types they name; a
// line table maps each instruction's code to its line.
#include <memory>

namespace llvm
{
  class Module;
}

namespace tpde_llvm
{
  class DebugWriter;
}

// A writer for the module's object, or none when the module has no debug information.
std::unique_ptr<tpde_llvm::DebugWriter> tpdeDebugWriter(const llvm::Module& module);
