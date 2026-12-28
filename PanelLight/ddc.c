#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/i2c/IOI2CInterface.h>
#include <IOKit/graphics/IOGraphicsLib.h>
#include <mach/mach_time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
static unsigned char xorbuf(unsigned char seed,const unsigned char *v,unsigned n){while(n--)seed^=*v++;return seed;}
static int decode(const unsigned char *p,unsigned n,unsigned *level,unsigned *max){
    if(n!=11||p[0]!=0x6e||p[1]!=0x88||p[2]!=2||p[3]!=0||p[4]!=0x10||xorbuf(0x50,p,n))return 0;
    *max=256*p[6]+p[7];*level=256*p[8]+p[9];return *max>0&&*level<=*max;
}
static int tx(io_service_t bus,int set,unsigned value,unsigned *level,unsigned *max){
    unsigned char packet[7]={0x51,set?0x84:0x82,set?3:1,0x10,value>>8,value&255,0},reply[11]={0};
    unsigned len=set?7:5;packet[len-1]=xorbuf(0x6e,packet,len-1);
    IOI2CRequest req={0};req.sendAddress=0x6e;req.sendTransactionType=kIOI2CSimpleTransactionType;
    req.sendBytes=len;req.sendBuffer=(vm_address_t)packet;
    if(!set){
        mach_timebase_info_data_t tb;mach_timebase_info(&tb);req.minReplyDelay=60000000ULL*tb.denom/tb.numer;
        req.replyAddress=0x6f;req.replyTransactionType=kIOI2CDDCciReplyTransactionType;
        req.replyBytes=sizeof(reply);req.replyBuffer=(vm_address_t)reply;
    }
    IOI2CConnectRef c=NULL;IOReturn r=IOI2CInterfaceOpen(bus,0,&c);
    if(!r){r=IOI2CSendRequest(c,0,&req);IOI2CInterfaceClose(c,0);}
    if(r||req.result){printf("DDC IOKit=0x%x result=0x%x\n",(unsigned)r,(unsigned)req.result);return 0;}
    if(set)return 1;
    if(!decode(reply,req.replyBytes,level,max)){puts("无有效 VCP 0x10 回复，跳过调光。");return 0;}
    printf("亮度 %u/%u\n",*level,*max);return 1;
}
static int num(io_service_t s,CFStringRef key){
    CFTypeRef v=IORegistryEntryCreateCFProperty(s,key,NULL,0);int x=-1;
    if(v&&CFGetTypeID(v)==CFNumberGetTypeID())CFNumberGetValue(v,kCFNumberIntType,&x);
    if(v)CFRelease(v);return x;
}
#ifdef STANDALONE_DDC
static int check(io_service_t bus,int trial){
    unsigned v=0,m=0,a=0,b=0;
    if(!tx(bus,0,0,&v,&m))return 0;
    if(!trial||!isatty(0)||m<10||v*5<m)return 1;
    unsigned dest=(v*10>m*7?45:90)*m/100;
    printf("输入 TEST 试调此屏至 %u，3 秒后尝试恢复 %u；回车跳过：",dest,v);fflush(stdout);
    char line[16];if(!fgets(line,sizeof(line),stdin)||strcmp(line,"TEST\n"))return 1;
    if(!tx(bus,0,0,&a,&b)||a!=v||b!=m){puts("原值变化，取消。");return 0;}
    usleep(150000);
    if(!tx(bus,1,dest,NULL,NULL))return 0;
    sleep(3);int seen=tx(bus,0,0,&a,&b)&&a==dest&&b==m;
    usleep(150000);
    if(!tx(bus,1,v,NULL,NULL)){puts("恢复请求失败，请用显示器菜单恢复。");return 0;}
    usleep(500000);
    if(!tx(bus,0,0,&a,&b)||a!=v||b!=m){puts("恢复未确认，请检查显示器菜单。");return 0;}
    puts(seen?"试调及恢复读回一致，请确认肉眼效果。":"恢复读回一致，试调值未确认。");return seen;
}
int main(int argc,char **argv){
    if(argc!=2||(strcmp(argv[1],"status")&&strcmp(argv[1],"trial")))return 2;
    signal(SIGINT,SIG_IGN);signal(SIGHUP,SIG_IGN);signal(SIGPIPE,SIG_IGN);
    io_iterator_t it=0;if(IOServiceGetMatchingServices(kIOMainPortDefault,IOServiceMatching("NVRMNVDAFramebuffer"),&it))return 1;
    io_service_t fb;int found=0,good=0;
    while((fb=IOIteratorNext(it))){
        io_iterator_t children=0;int vid=-1,pid=-1,n=0;
        if(!IORegistryEntryCreateIterator(fb,kIOServicePlane,kIORegistryIterateRecursively,&children)){
            io_service_t s;while((s=IOIteratorNext(children))){
                if(IOObjectConformsTo(s,"IODisplay")){n++;vid=num(s,CFSTR("DisplayVendorID"));pid=num(s,CFSTR("DisplayProductID"));}
                IOObjectRelease(s);
            }IOObjectRelease(children);
        }
        if(n==1&&vid>0&&pid>0&&!(vid==3502&&pid==5608)){
            IOItemCount count=0;IOReturn r=IOFBGetI2CInterfaceCount(fb,&count);
            printf("外屏 %04X:%04X fb%d 总线=%u 状态=0x%x\n",vid,pid,num(fb,CFSTR("IOFBDependentIndex")),(unsigned)count,(unsigned)r);found++;
            io_service_t bus=0;if(!r&&count==1&&!IOFBCopyI2CInterfaceForBus(fb,0,&bus)){
                good+=check(bus,!strcmp(argv[1],"trial"));IOObjectRelease(bus);
            }
        }
        IOObjectRelease(fb);
    }
    IOObjectRelease(it);if(!found)puts("未找到外屏");return found&&good==found?0:1;
}
#endif
