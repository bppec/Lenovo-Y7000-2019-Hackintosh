#include <IOKit/IOService.h>
#include <IOKit/IOWorkLoop.h>
#include <IOKit/IOTimerEventSource.h>
#include <IOKit/hid/IOHIDInterface.h>
#include <IOKit/hid/IOHIDElement.h>
#include <libkern/c++/OSArray.h>
#include <libkern/c++/OSBoolean.h>
#include <kern/clock.h>
#include "Toggle.h"

// Secondary match category. Never open or seize the interface. Only read the
// cached Num Lock element, not keyboard reports or other keys.
class Y7000NumLock : public IOService {
    OSDeclareDefaultStructors(Y7000NumLock)
    IOHIDElement *key=nullptr, *led=nullptr;
    IOWorkLoop *loop=nullptr;
    IOTimerEventSource *timer=nullptr;
    bool running=false;
    Toggle state{};
    clock_sec_t last=0;
    void apply(){
        led->setValue(state.on ? 1 : 0);
        setProperty("NumLockRequested",state.on);
        setProperty("NumLockCachedValue",led->getValue(),32);
        setProperty("NumLockPressCount",state.presses,32);
    }
    static void tick(OSObject *owner,IOTimerEventSource *source){
        auto self=static_cast<Y7000NumLock *>(owner);
        if(!self->running || self->isInactive()) return;
        clock_sec_t now;clock_nsec_t ns;
        clock_get_calendar_nanotime(&now,&ns);
        bool gap=self->last && now>self->last+2;
        self->last=now;
        if(self->state.sample(self->key->getValue()!=0,gap)) self->apply();
        if(self->running) source->setTimeoutMS(25);
    }
public:
    bool start(IOService *provider) override;
    void stop(IOService *provider) override;
};
OSDefineMetaClassAndStructors(Y7000NumLock,IOService)

bool Y7000NumLock::start(IOService *provider){
    auto hid=OSDynamicCast(IOHIDInterface,provider);
    if(!hid || hid->getVendorID()!=0x048d || hid->getProductID()!=0xc100 ||
       hid->getLocationID()!=0x14800000 || hid->getProperty("Built-In")!=kOSBooleanTrue ||
       !hid->getTransport() || !hid->getTransport()->isEqualTo("USB")) return false;
    if(!IOService::start(provider)) return false;
    OSArray *items=hid->createMatchingElements();
    if(items){
        for(unsigned i=0;i<items->getCount();++i){
            auto e=OSDynamicCast(IOHIDElement,items->getObject(i));
            if(!e || e->getReportID()!=1 || e->getReportSize()!=1)continue;
            if(!led && e->getType()==kIOHIDElementTypeOutput && e->getUsagePage()==8 && e->getUsage()==1){led=e;led->retain();}
            if(!key && e->getType()==kIOHIDElementTypeInput_Button && e->getUsagePage()==7 && e->getUsage()==0x53){key=e;key->retain();}
        }
        items->release();
    }
    if(led)apply();
    if(led && key){
        state.held=key->getValue()!=0;
        loop=IOWorkLoop::workLoop();
        timer=IOTimerEventSource::timerEventSource(this,tick);
        if(loop && timer && loop->addEventSource(timer)==kIOReturnSuccess){
            running=timer->setTimeoutMS(25)==kIOReturnSuccess;
            if(!running)loop->removeEventSource(timer);
        }
    }
    setProperty("NumLockMode",running?"toggle":(!led?"no-output":(!key?"init-only-no-input":"init-only-timer-error")));
    registerService();return true;
}
void Y7000NumLock::stop(IOService *provider){
    if(running){
        loop->runAction([](OSObject *owner,void*,void*,void*,void*) -> IOReturn {
            auto self=static_cast<Y7000NumLock *>(owner);
            self->running=false;
            self->timer->disable();self->timer->cancelTimeout();
            return kIOReturnSuccess;
        },this);
        loop->removeEventSource(timer);
    }
    OSSafeReleaseNULL(timer);OSSafeReleaseNULL(loop);
    OSSafeReleaseNULL(key);OSSafeReleaseNULL(led);
    IOService::stop(provider);
}
