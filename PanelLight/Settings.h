#import <ServiceManagement/ServiceManagement.h>
static NSArray *factoryKeys(void){return @[@[@(kVK_UpArrow),@(controlKey|optionKey),@"↑"],@[@(kVK_DownArrow),@(controlKey|optionKey),@"↓"]];}
static NSString *keyTitle(NSArray *a){
    unsigned m=[a[1] unsignedIntValue];return [NSString stringWithFormat:@"%@%@%@%@%@",m&controlKey?@"⌃":@"",m&optionKey?@"⌥":@"",m&shiftKey?@"⇧":@"",m&cmdKey?@"⌘":@"",a[2]];
}
@interface Preferences:NSObject<NSWindowDelegate>{EventHotKeyRef refs[2];}
@property(copy) NSArray *bindings;
@property(copy) void (^changed)(void);
@property BOOL active;
@property NSWindow *window;
@property NSButton *login;
@property NSArray<NSButton*> *buttons;
@property NSTextField *message;
@property id monitor;
@property NSInteger recording;
@end
@implementation Preferences
-(void)unregisterKeys{for(int i=0;i<2;i++)if(refs[i]){UnregisterEventHotKey(refs[i]);refs[i]=NULL;}_active=NO;}
-(BOOL)install:(NSArray*)bindings{
    [self unregisterKeys];
    for(unsigned i=0;i<2;i++){
        NSArray *b=bindings[i];
        if(RegisterEventHotKey([b[0] unsignedIntValue],[b[1] unsignedIntValue],(EventHotKeyID){'PL50',i+1},GetApplicationEventTarget(),0,&refs[i])){[self unregisterKeys];return NO;}
    }
    _bindings=bindings;_active=YES;return YES;
}
-(instancetype)init{
    if((self=[super init])){
        _recording=-1;_bindings=[NSUserDefaults.standardUserDefaults arrayForKey:@"shortcuts"]?:factoryKeys();
        [self install:_bindings];
    }return self;
}
-(void)titles{for(NSButton *b in _buttons)b.title=keyTitle(_bindings[b.tag]);}
-(void)cancelRecording{
    if(_monitor){[NSEvent removeMonitor:_monitor];_monitor=nil;[self install:_bindings];}
    _recording=-1;[self titles];_message.stringValue=_active?@"点击快捷键后按下新组合，Esc 取消。":@"快捷键冲突，请重新录制。";
}
-(void)saveKeys:(NSArray*)keys{
    [self cancelRecording];
    if([keys[0][0] isEqual:keys[1][0]]&&[keys[0][1] isEqual:keys[1][1]]){_message.stringValue=@"增加和降低亮度不能使用相同的快捷键。";return;}
    if([self install:keys]) {[NSUserDefaults.standardUserDefaults setObject:keys forKey:@"shortcuts"];_message.stringValue=@"已保存，快捷键已生效。";}
    else{[self install:_bindings];_message.stringValue=@"组合键已被占用，未保存，请换一个。";}
    [self titles];if(_changed)_changed();
}
-(void)capture:(NSButton*)button{
    [self cancelRecording];[self unregisterKeys];_recording=button.tag;button.title=@"请按键…";
    _message.stringValue=@"按住 ⌃、⌥ 或 ⌘，再按字母、数字或方向键。";
    __weak Preferences *weakSelf=self;
    _monitor=[NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent *e){
        Preferences *p=weakSelf;if(!p||p.recording<0)return e;
        if(e.keyCode==kVK_Escape){[p cancelRecording];return nil;}
        NSEventModifierFlags f=e.modifierFlags;
        unsigned m=(f&NSEventModifierFlagControl?controlKey:0)|(f&NSEventModifierFlagOption?optionKey:0)|(f&NSEventModifierFlagCommand?cmdKey:0)|(f&NSEventModifierFlagShift?shiftKey:0);
        NSString *k=@{@(kVK_UpArrow):@"↑",@(kVK_DownArrow):@"↓",@(kVK_LeftArrow):@"←",@(kVK_RightArrow):@"→"}[@(e.keyCode)];
        if(!k){k=e.charactersIgnoringModifiers.uppercaseString;if(k.length!=1||![@"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-=[],./;" containsString:k])k=nil;}
        if(!k||!(m&(controlKey|optionKey|cmdKey))){NSBeep();return nil;}
        NSMutableArray *a=p.bindings.mutableCopy;a[p.recording]=@[@(e.keyCode),@(m),k];[p saveKeys:a];return nil;
    }];
}
-(void)reset:(id)sender{(void)sender;[self saveKeys:factoryKeys()];}
-(void)loginStatus{
    SMAppServiceStatus s=SMAppService.mainAppService.status;
    _login.state=s==SMAppServiceStatusEnabled?NSControlStateValueOn:NSControlStateValueOff;
    _login.title=s==SMAppServiceStatusRequiresApproval?@"登录时自动启动（需系统批准）":@"登录时自动启动";
}
-(void)toggleLogin:(id)sender{
    (void)sender;[self cancelRecording];SMAppService *svc=SMAppService.mainAppService;NSError *err=nil;
    if(svc.status==SMAppServiceStatusRequiresApproval){[SMAppService openSystemSettingsLoginItems];return;}
    BOOL ok=_login.state==NSControlStateValueOn?[svc registerAndReturnError:&err]:[svc unregisterAndReturnError:&err];
    [self loginStatus];
    if(!ok){NSAlert *a=[NSAlert new];a.messageText=@"无法更新登录项";a.informativeText=err.localizedDescription?:@"请将应用移入“应用程序”文件夹后重新打开。";[a runModal];}
    else if(svc.status==SMAppServiceStatusRequiresApproval)[SMAppService openSystemSettingsLoginItems];
}
-(void)systemLogin:(id)sender{(void)sender;[SMAppService openSystemSettingsLoginItems];}
-(void)windowDidBecomeKey:(NSNotification*)n{(void)n;[self loginStatus];}
-(void)windowDidResignKey:(NSNotification*)n{(void)n;[self cancelRecording];}
-(void)windowWillClose:(NSNotification*)n{(void)n;[self cancelRecording];_window.delegate=nil;_window=nil;_buttons=nil;_login=nil;_message=nil;}
-(void)open:(id)sender{
    (void)sender;
    if(!_window){
        _window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,420,310) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:YES];
        _window.title=@"双屏亮度 · 设置";_window.releasedWhenClosed=NO;_window.delegate=self;[_window center];NSView *v=_window.contentView;
        NSImageView *logo=[[NSImageView alloc]initWithFrame:NSMakeRect(16,239,56,56)];logo.image=NSApp.applicationIconImage;[v addSubview:logo];
        [v addSubview:label(@"双屏亮度",NSMakeRect(80,266,290,23),17,YES)];
        NSTextField *sub=label(@"内屏原生背光 · 外屏 DDC/CI    0.5.1",NSMakeRect(80,245,310,18),12,NO);sub.textColor=NSColor.secondaryLabelColor;[v addSubview:sub];
        _login=[NSButton checkboxWithTitle:@"登录时自动启动" target:self action:@selector(toggleLogin:)];_login.frame=NSMakeRect(23,197,251,26);[v addSubview:_login];
        NSButton *sys=[NSButton buttonWithTitle:@"系统登录项…" target:self action:@selector(systemLogin:)];sys.frame=NSMakeRect(278,194,123,32);[v addSubview:sys];
        NSBox *sep=[NSBox new];sep.boxType=NSBoxSeparator;sep.frame=NSMakeRect(24,181,372,1);[v addSubview:sep];
        [v addSubview:label(@"全局快捷键",NSMakeRect(24,149,210,22),14,YES)];
        NSMutableArray *arr=[NSMutableArray array];for(int i=0;i<2;i++){
            [v addSubview:label(i?@"降低亮度  −5%":@"提高亮度  +5%",NSMakeRect(25,116-38*i,200,20),13,NO)];
            NSButton *b=[NSButton buttonWithTitle:@"" target:self action:@selector(capture:)];b.tag=i;b.frame=NSMakeRect(235,110-38*i,166,32);[v addSubview:b];[arr addObject:b];
        }_buttons=arr;[self titles];
        _message=label(@"",NSMakeRect(24,47,380,20),12,NO);_message.textColor=NSColor.secondaryLabelColor;[v addSubview:_message];[self cancelRecording];
        NSButton *reset=[NSButton buttonWithTitle:@"恢复默认快捷键" target:self action:@selector(reset:)];reset.frame=NSMakeRect(251,9,150,32);[v addSubview:reset];
    }
    [NSApp activateIgnoringOtherApps:YES];[_window makeKeyAndOrderFront:nil];
}
@end
