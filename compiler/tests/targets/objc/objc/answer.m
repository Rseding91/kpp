#import <Foundation/Foundation.h>
#include "answer.h"

#if !__has_feature(objc_arc)
#error "CLibrary::objcArc: this file is compiled with -fobjc-arc"
#endif

int objc_answer(void)
{
  @autoreleasepool
  {
    NSNumber* number = @42;
    return [number intValue];
  }
}
