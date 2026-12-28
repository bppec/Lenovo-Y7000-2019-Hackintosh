#include "Toggle.h"
#include <cassert>
int main(){Toggle t; assert(t.on && !t.sample(false,false));assert(t.sample(true,false)&&!t.on);for(int i=0;i<200;i++)assert(!t.sample(true,false));assert(!t.sample(false,false));assert(t.sample(false,true)&&!t.on);assert(t.sample(true,false)&&t.on);assert(t.sample(true,true)&&t.on);assert(!t.sample(false,false));assert(t.presses==2);}
