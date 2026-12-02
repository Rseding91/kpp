// the declaration of source_location_default_of_a_declaration.cpp's report, which gives its location's default
#pragma once
#include <source_location>

unsigned report(const char* what, const std::source_location location = std::source_location::current());
