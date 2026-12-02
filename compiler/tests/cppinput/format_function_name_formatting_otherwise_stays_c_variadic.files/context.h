#pragma once

// Unreal Navmesh's rcContext (Recast.h): its log declared here, defined in the file that includes this one.
class Context
{
public:
  void log(int category, const char* format, ...);

  int total = 0;
};
