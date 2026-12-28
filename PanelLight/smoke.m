#define main utility_main
#import "main.m"
#undef main
#include <assert.h>
int main(void){@autoreleasepool{
    [NSApplication sharedApplication];
    Controller *c=[Controller new];c.menu=[NSMenu new];c.prefs=[Preferences new];c.panels=@[[Panel new]];c.panels.firstObject.name=@"测试屏幕";
    [c menuNeedsUpdate:c.menu];assert([c.menu itemWithTitle:@"设置…"]);
    [c.prefs open:nil];assert(c.prefs.window && c.prefs.buttons.count==2);
    [c.prefs capture:c.prefs.buttons[0]];assert(c.prefs.monitor);
    [c.prefs cancelRecording];assert(!c.prefs.monitor);
    printf("login state=%ld, shortcuts=%s %s\n",(long)c.prefs.login.state,c.prefs.buttons[0].title.UTF8String,c.prefs.buttons[1].title.UTF8String);
    [c.prefs.window close];assert(!c.prefs.window);puts("UI smoke OK");
}return 0;}
