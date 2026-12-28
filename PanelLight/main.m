#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>
#include "ddc.c"

@interface Panel:NSObject
@property io_service_t display,bus;
@property int vid,pid,port,percent;
@property unsigned scale;
@property BOOL internal,valid;
@property uint64_t ident;
@property(copy) NSString *name;
@property NSSlider *slider;
@property NSTextField *value;
@property NSUInteger revision;
@property NSTimer *timer;
@end
@implementation Panel
-(void)dealloc{if(_display)IOObjectRelease(_display);if(_bus)IOObjectRelease(_bus);}
-(BOOL)live{
    io_service_t s=IOServiceGetMatchingService(kIOMainPortDefault,IORegistryEntryIDMatching(_ident));
    if(!s)return NO;
    BOOL ok=IOObjectIsEqualTo(s,_display)&&num(s,CFSTR("DisplayProductID"))==_pid&&num(s,CFSTR("DisplayVendorID"))==_vid;
    IOObjectRelease(s);return ok;
}
-(int)readLevel{
    if(![self live])return -1;
    unsigned v=0,m=0;
    if(_internal){
        SInt32 a=0,b=0,c=0;
        if(IODisplayGetIntegerRangeParameter(_display,0,CFSTR("brightness"),&a,&b,&c)||b||c<10||a<0||a>c)return -1;
        v=a;m=c;
    }else if(!_bus||!tx(_bus,0,0,&v,&m)||m<10)return -1;
    _scale=m;return (int)lround(100.0*v/m);
}
-(int)apply:(int)p{
    if(p<5||p>100||!_scale||![self live])return -1;
    unsigned dest=MAX(1L,lround((double)p*_scale/100));
    if(_internal){if(IODisplaySetIntegerParameter(_display,0,CFSTR("brightness"),dest))return -1;}
    else if(!_bus||!tx(_bus,1,dest,NULL,NULL))return -1;
    usleep(_internal?120000:250000);
    return [self readLevel];
}
@end
static NSArray<Panel*> *scan(void){
    NSMutableArray *list=[NSMutableArray array];io_iterator_t it=0;
    if(IOServiceGetMatchingServices(kIOMainPortDefault,IOServiceMatching("NVRMNVDAFramebuffer"),&it))return list;
    io_service_t fb;
    while((fb=IOIteratorNext(it))){
        io_iterator_t children=0;int n=0;Panel *p=[Panel new];p.port=num(fb,CFSTR("IOFBDependentIndex"));
        if(!IORegistryEntryCreateIterator(fb,kIOServicePlane,kIORegistryIterateRecursively,&children)){
            io_service_t s;
            while((s=IOIteratorNext(children))){
                if(IOObjectConformsTo(s,"IODisplay")&&++n==1){
                    p.vid=num(s,CFSTR("DisplayVendorID"));p.pid=num(s,CFSTR("DisplayProductID"));
                    p.internal=IOObjectConformsTo(s,"AppleBacklightDisplay")||(p.vid==3502&&p.pid==5608);
                    uint64_t ident=0;IORegistryEntryGetRegistryEntryID(s,&ident);p.ident=ident;p.display=s;continue;
                }
                IOObjectRelease(s);
            }IOObjectRelease(children);
        }
        if(n==1&&p.ident&&p.vid>0&&p.pid>0){
            IOItemCount count=0;io_service_t bus=0;
            if(!p.internal&&!IOFBGetI2CInterfaceCount(fb,&count)&&count==1&&!IOFBCopyI2CInterfaceForBus(fb,0,&bus))p.bus=bus;
            p.percent=[p readLevel];p.valid=p.percent>=0;[list addObject:p];
        }
        IOObjectRelease(fb);
    }
    IOObjectRelease(it);return list;
}
static BOOL matches(Panel *p,NSScreen *s){
    CGDirectDisplayID d=[s.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
    return !!CGDisplayIsBuiltin(d)==!!p.internal&&(int)CGDisplayVendorNumber(d)==p.vid&&(int)CGDisplayModelNumber(d)==p.pid;
}
static NSTextField *label(NSString *text,NSRect frame,CGFloat size,BOOL strong){
    NSTextField *l=[NSTextField labelWithString:text];l.frame=frame;l.font=[NSFont systemFontOfSize:size weight:strong?NSFontWeightSemibold:NSFontWeightRegular];l.lineBreakMode=NSLineBreakByTruncatingTail;return l;
}
#import "Settings.h"
@interface Controller:NSObject<NSApplicationDelegate,NSMenuDelegate>
@property Preferences *prefs;
@property NSInteger pendingSteps;
@property Panel *pendingPanel;
@property NSStatusItem *item;
@property NSMenu *menu;
@property NSArray<Panel*> *panels;
@property dispatch_queue_t io;
@property BOOL sync,sleeping,keys;
@property NSUInteger gen;
@property NSTimer *rescan;
-(void)step:(int)delta;
@end
static OSStatus keyHandler(EventHandlerCallRef next,EventRef event,void *ctx){
    (void)next;EventHotKeyID key={0};if(GetEventParameter(event,kEventParamDirectObject,typeEventHotKeyID,NULL,sizeof(key),NULL,&key)||key.signature!='PL50')return eventNotHandledErr;
    [(__bridge Controller*)ctx step:key.id==1?5:-5];return noErr;
}
@implementation Controller
-(void)applicationDidFinishLaunching:(NSNotification*)note{
    (void)note;_io=dispatch_queue_create("local.y7000.brightness",dispatch_queue_attr_make_with_autorelease_frequency(DISPATCH_QUEUE_SERIAL,DISPATCH_AUTORELEASE_FREQUENCY_WORK_ITEM));
    _sync=[NSUserDefaults.standardUserDefaults boolForKey:@"sync"];
    _item=[[NSStatusBar systemStatusBar] statusItemWithLength:NSVariableStatusItemLength];
    _item.button.image=[NSImage imageWithSystemSymbolName:@"sun.max.fill" accessibilityDescription:@"双屏亮度"];
    _item.button.toolTip=@"双屏亮度 · 点击调节";_menu=[NSMenu new];_menu.delegate=self;_menu.autoenablesItems=NO;_item.menu=_menu;
    NSNotificationCenter *w=[NSWorkspace sharedWorkspace].notificationCenter;
    for(NSString *n in @[NSWorkspaceWillSleepNotification,NSWorkspaceScreensDidSleepNotification])[w addObserver:self selector:@selector(sleep:) name:n object:nil];
    for(NSString *n in @[NSWorkspaceDidWakeNotification,NSWorkspaceScreensDidWakeNotification])[w addObserver:self selector:@selector(change:) name:n object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(change:) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    EventTypeSpec e={kEventClassKeyboard,kEventHotKeyPressed};
    _keys=!InstallApplicationEventHandler(keyHandler,1,&e,(__bridge void*)self,NULL);
    _prefs=[Preferences new];__weak Controller *weakSelf=self;
    _prefs.changed=^{if(weakSelf.menu.numberOfItems>1)[weakSelf rebuild];};
    [_menu addItemWithTitle:@"双屏亮度" action:nil keyEquivalent:@""];
    [self refresh];
}
-(void)sleep:(NSNotification*)n{(void)n;_sleeping=YES;_gen++;[_rescan invalidate];for(Panel *p in _panels)[p.timer invalidate];}
-(void)change:(NSNotification*)n{
    [self sleep:n];_rescan=[NSTimer scheduledTimerWithTimeInterval:1.5 repeats:NO block:^(NSTimer *t){(void)t;self.sleeping=NO;[self refresh];}];
}
-(void)refresh{
    if(_sleeping)return;
    NSUInteger g=++_gen;
    dispatch_async(_io,^{NSArray *ps=scan();dispatch_async(dispatch_get_main_queue(),^{
        if(g!=self.gen)return;
        self.panels=ps;
        for(Panel *p in ps){
            p.name=p.internal?@"内置显示器":[NSString stringWithFormat:@"外接显示器 · %04X:%04X",p.vid,p.pid];
            for(NSScreen *s in NSScreen.screens)if(!p.internal&&matches(p,s))p.name=s.localizedName;
            int same=0;for(Panel *a in ps)if(a.vid==p.vid&&a.pid==p.pid)same++;
            if(same>1)p.name=[p.name stringByAppendingFormat:@" · fb%d",p.port];
        }
        if(self.menu.numberOfItems>1)[self rebuild];
    });});
}
-(void)menuNeedsUpdate:(NSMenu*)m{if(m.numberOfItems<=1)[self rebuild];}
-(void)menuDidClose:(NSMenu*)m{
    dispatch_async(dispatch_get_main_queue(),^{
        [m removeAllItems];[m addItemWithTitle:@"双屏亮度" action:nil keyEquivalent:@""];for(Panel *p in self.panels){p.slider=nil;p.value=nil;}
    });
}
-(void)menuWillOpen:(NSMenu*)m{
    (void)m;if(_sleeping)return;
    for(Panel *p in _panels){
        NSUInteger rev=p.revision;if(p.timer.valid)continue;
        dispatch_async(_io,^{int level=[p readLevel];dispatch_async(dispatch_get_main_queue(),^{
            if(p.revision==rev&&[self.panels containsObject:p])[self show:p level:level];
        });});
    }
}
-(void)show:(Panel*)p level:(int)x{
    p.valid=x>=0;p.slider.enabled=p.valid;
    if(p.valid){p.percent=x;p.slider.integerValue=x;p.value.stringValue=[NSString stringWithFormat:@"%d%%",x];}
    else p.value.stringValue=@"不可用";
}
-(void)rebuild{
    [_menu removeAllItems];NSMenuItem *head=[_menu addItemWithTitle:@"双屏亮度" action:nil keyEquivalent:@""];head.enabled=NO;
    if(!_panels.count){NSMenuItem *empty=[_menu addItemWithTitle:_panels?@"未找到显示器":@"正在读取显示器…" action:nil keyEquivalent:@""];empty.enabled=NO;}
    for(Panel *p in _panels){
        NSView *row=[[NSView alloc]initWithFrame:NSMakeRect(0,0,312,80)];
        NSImageView *icon=[[NSImageView alloc]initWithFrame:NSMakeRect(18,49,22,20)];icon.image=[NSImage imageWithSystemSymbolName:p.internal?@"laptopcomputer":@"display" accessibilityDescription:nil];[row addSubview:icon];
        [row addSubview:label(p.name,NSMakeRect(48,50,188,19),14,YES)];
        p.value=label(@"",NSMakeRect(232,50,60,19),14,YES);p.value.alignment=NSTextAlignmentRight;[row addSubview:p.value];
        NSTextField *sub=label(p.internal?@"macOS 原生背光":p.bus?@"DDC/CI · 硬件亮度":@"未检测到 DDC/CI 总线",NSMakeRect(48,33,245,16),11,NO);sub.textColor=NSColor.secondaryLabelColor;[row addSubview:sub];
        p.slider=[NSSlider sliderWithValue:50 minValue:5 maxValue:100 target:self action:@selector(move:)];p.slider.frame=NSMakeRect(16,6,280,23);p.slider.continuous=YES;[p.slider setAccessibilityLabel:p.name];[row addSubview:p.slider];[self show:p level:p.percent];
        NSMenuItem *mi=[NSMenuItem new];mi.view=row;[_menu addItem:mi];
    }
    [_menu addItem:NSMenuItem.separatorItem];NSMenuItem *sync=[_menu addItemWithTitle:@"同步调节所有可用屏幕" action:@selector(toggle:) keyEquivalent:@""];sync.target=self;sync.state=_sync?NSControlStateValueOn:NSControlStateValueOff;
    NSString *summary=(_keys&&_prefs.active)?[NSString stringWithFormat:@"%@ / %@   鼠标所在屏幕 ±5%%",keyTitle(_prefs.bindings[0]),keyTitle(_prefs.bindings[1])]:@"快捷键不可用，请检查设置";
    NSMenuItem *hint=[_menu addItemWithTitle:summary action:nil keyEquivalent:@""];hint.enabled=NO;
    [_menu addItemWithTitle:@"设置…" action:@selector(open:) keyEquivalent:@","].target=_prefs;
    [_menu addItem:NSMenuItem.separatorItem];[_menu addItemWithTitle:@"重新检测显示器" action:@selector(reload:) keyEquivalent:@"r"].target=self;
    [_menu addItemWithTitle:@"退出双屏亮度" action:@selector(terminate:) keyEquivalent:@"q"].target=NSApp;
}
-(void)toggle:(NSMenuItem*)i{_sync=!_sync;[NSUserDefaults.standardUserDefaults setBool:_sync forKey:@"sync"];i.state=_sync?NSControlStateValueOn:NSControlStateValueOff;}
-(void)reload:(id)sender{(void)sender;[self refresh];}
-(void)adjust:(Panel*)source to:(int)x{
    if(_sleeping||!source.valid)return;
    ++_gen;x=MAX(5,MIN(x,100));
    for(Panel *p in _panels)if(p.valid&&(_sync||p==source)){
        [p.timer invalidate];NSUInteger rev=++p.revision;
        [self show:p level:x];
        p.timer=[NSTimer timerWithTimeInterval:0.13 repeats:NO block:^(NSTimer *t){
            (void)t;p.timer=nil;
            if(self.sleeping||![self.panels containsObject:p])return;
            dispatch_async(self.io,^{int v=[p apply:x];dispatch_async(dispatch_get_main_queue(),^{
                if(p.revision==rev&&[self.panels containsObject:p])[self show:p level:v];
            });});
        }];[[NSRunLoop mainRunLoop] addTimer:p.timer forMode:NSRunLoopCommonModes];
    }
}
-(void)move:(NSSlider*)s{for(Panel *p in _panels)if(s==p.slider){[self adjust:p to:(int)s.integerValue];break;}}
-(void)step:(int)delta{
    NSPoint pt=NSEvent.mouseLocation;Panel *src=nil;
    for(NSScreen *s in NSScreen.screens)if(NSPointInRect(pt,s.frame))for(Panel *p in _panels)if(matches(p,s)){
        if(src){NSBeep();return;}src=p;
    }
    if(!src.valid||_sleeping){NSBeep();return;}
    if(src.timer.valid){[self adjust:src to:src.percent+delta];return;}
    if(_pendingPanel==src){_pendingSteps=MAX(-100,MIN(100,_pendingSteps+delta));return;}
    _pendingPanel=src;_pendingSteps=delta;
    NSUInteger rev=src.revision;
    dispatch_async(_io,^{int current=[src readLevel];dispatch_async(dispatch_get_main_queue(),^{
        if(self.pendingPanel!=src)return;
        int change=(int)self.pendingSteps;self.pendingPanel=nil;self.pendingSteps=0;
        if(self.sleeping||![self.panels containsObject:src]||src.revision!=rev||!change)return;
        if(current<0){NSBeep();return;}
        [self adjust:src to:current+change];
    });});
}
@end
int main(int argc,char **argv){@autoreleasepool{
    if(argc==2&&!strcmp(argv[1],"--status")){
        for(Panel *p in scan())printf("fb%d %04X:%04X %s %d%% range=%u\n",p.port,p.vid,p.pid,p.internal?"native":"DDC",p.percent,p.scale);
        return 0;
    }
    NSApplication *app=[NSApplication sharedApplication];[app setActivationPolicy:NSApplicationActivationPolicyAccessory];
    __attribute__((objc_precise_lifetime)) Controller *controller=[Controller new];app.delegate=controller;[app run];return 0;
}}
