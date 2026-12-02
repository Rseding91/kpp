#import <Foundation/Foundation.h>
#include <string>
#include "answer.h"

#if !__has_feature(objc_arc)
#error "CLibrary::objcArc: this file is compiled with -fobjc-arc"
#endif

int objcpp_length(const char* text)
{
  @autoreleasepool
  {
    std::string copy(text);
    NSString* string = [NSString stringWithUTF8String:copy.c_str()];
    return int([string length]);
  }
}
