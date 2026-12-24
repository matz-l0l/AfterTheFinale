#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <setjmp.h>
#define MS __attribute__((ms_abi))
typedef void(MS *ScriptFn)(void);typedef void(MS *KeyFn)(uint32_t,uint16_t,uint8_t,int,int,int,int);typedef int(MS *Entry)(void*,uint32_t,void*);typedef struct{int running,ticking,busy,activeNodes;}Flow;
static ScriptFn script,unload;static KeyFn key;static int phase,changes,on,mode,unregistered,saving,mission,context,preference,writes,node_present;static uint64_t id,cells[3],ret,clock_ms;static int n;static jmp_buf done;
static void MS scriptRegister(void*m,ScriptFn f){assert(m&&f);script=f;}static void MS scriptUnregister(void*m){assert(m);unregistered++;}static void MS keyboardHandlerRegister(KeyFn f){key=f;}static void MS keyboardHandlerUnregister(KeyFn f){assert(key==f);key=0;}static void MS unloadHandlerRegister(void*m,ScriptFn f){assert(m&&f);unload=f;}
static uint32_t MS getHookVersion(void){return mode==4?0x001E00:0x001D02;}static uint32_t MS getGameVersion(void){return 1794606036;}static int MS getFlowState(Flow*f){*f=(Flow){1,!mission,0,882};return 1;}static int MS autosaveRunning(void){return saving;}
static int MS getLogPath(char*out,int cap){const char*p="C:\\Programi\\VODKA\\mods\\ViceHook.log";assert(cap>(int)strlen(p));strcpy(out,p);return strlen(p);}
static int MS MultiByteToWideChar(uint32_t cp,uint32_t flags,const char*src,int len,uint16_t*dst,int cap){assert(cp==65001&&flags==8&&len==-1);int i=0;do {assert(i<cap);dst[i]=(unsigned char)src[i];}while(src[i++]);return i;}
static void wcheck(const uint16_t*w,const char*a){for(;*a;a++,w++)assert(*w==(unsigned char)*a);assert(!*w);}
static uint32_t MS GetPrivateProfileIntW(const uint16_t*s,const uint16_t*k,int fallback,const uint16_t*p){wcheck(s,"General");wcheck(k,"Enabled");wcheck(p,"C:\\Programi\\VODKA\\mods\\AfterTheFinale.ini");assert(fallback==0);return preference;}
static int MS WritePrivateProfileStringW(const uint16_t*s,const uint16_t*k,const uint16_t*v,const uint16_t*p){wcheck(s,"General");wcheck(k,"Enabled");wcheck(p,"C:\\Programi\\VODKA\\mods\\AfterTheFinale.ini");assert((v[0]=='0'||v[0]=='1')&&!v[1]);preference=v[0]-'0';writes++;return 1;}
static uint64_t MS GetTickCount64(void){return clock_ms;}
static int MS flowRun(const char*cmd,char*out,int cap){assert(strcmp(cmd,"guid F729F426")==0);if(!node_present)return 0;snprintf(out,cap,"program 0x1328000000  runner type rec 0x1328BDD578 (hash 0x8976664462BD8B56)  state rec 0x1328C5B9D0  provider rec 0x1328BBF428\nrunner 0x26494EF30  state 0x%X  active nodes 882  (runners: 0x26494EF30:882; the biggest is used)\nnode 0xF729F426  content GUID 11BCFCA1F13F0E4D98619CA3EB8E8A46  name unknown (only the chain to chapter 2 is known)  type 0x5CCD7730 (codes 0..1)  behaviour 0x264BD0930  result 0  listening 1  deferred 0x264BA6930",context);if(mode==7){char*q=strstr(out,"11BCFCA1");assert(q);q[0]='2';}return 1;}
static int MS nativeExists(uint64_t x){return x==0x4EF42D5028285F5FULL||x==0x7467DC6EF5A16C74ULL;}static void MS nativeInit(uint64_t x){id=x;n=0;}static void MS nativePush64(uint64_t x){assert(n<3);cells[n++]=x;}static uint64_t* MS nativeCall(void){assert(n>=2&&cells[0]==0x4D0E3FF1A1FCBC11ULL&&cells[1]==0x468A8EEBA39C6198ULL);if(id==0x7467DC6EF5A16C74ULL){assert(n==3&&cells[2]<=1&&!saving&&!mission&&node_present);on=(int)cells[2];changes++;}else assert(id==0x4EF42D5028285F5FULL&&n==2);ret=on;return &ret;}
static void MS logLine(const char*s){assert(s);}static void MS showNotification(const char*s){assert(s);}static void press(unsigned k){assert(key);key(k,1,0,0,0,0,0);key(k,1,0,0,0,1,1);}
static void MS scriptWait(uint32_t ms){(void)ms;clock_ms+=5010;if(mode==4){assert(!key&&changes==0);longjmp(done,1);}assert(key);switch(mode){
case 0:/* first toggle, auto reapply on new save, restore and stop polling */switch(phase++){
case 0:assert(changes==0&&on&&!preference);press(0x21);break;
case 1:assert(changes==0&&on);press(0x22);break;
case 2:assert(changes==1&&!on&&preference&&writes==1);context++;on=1;break;
case 3:assert(changes==2&&!on);press(0x22);break;
case 4:assert(changes==3&&on&&!preference&&writes==2);break;
case 5:assert(changes==3&&on);longjmp(done,1);default:assert(0);}break;
case 1:/* startup persisted on, then unload restores without clearing preference */switch(phase++){
case 0:assert(changes==0&&on&&preference);break;
case 1:assert(changes==1&&!on&&writes==0);unload();assert(changes==2&&on&&preference);longjmp(done,1);default:assert(0);}break;
case 2:/* startup enabled, autosave in progress -> wait */switch(phase++){
case 0:assert(changes==0);saving=1;break;
case 1:assert(changes==0&&on);saving=0;break;
case 2:assert(changes==1&&!on);longjmp(done,1);default:assert(0);}break;
case 3:/* startup enabled, mission running -> wait */switch(phase++){
case 0:assert(changes==0);mission=1;break;
case 1:assert(changes==0&&on);mission=0;break;
case 2:assert(changes==1&&!on);longjmp(done,1);default:assert(0);}break;
case 5:/* target absent: no writes; arm only when correct node later appears */switch(phase++){
case 0:assert(changes==0);node_present=0;break;
case 1:assert(changes==0&&on);node_present=1;break;
case 2:assert(changes==1&&!on);longjmp(done,1);default:assert(0);}break;
case 6:/* stale context must not be enabled on turning off */switch(phase++){
case 0:press(0x22);break;
case 1:assert(changes==1&&!on&&preference);context++; /* simulate another save already disabled */press(0x22);break;
case 2:assert(changes==1&&!on&&!preference);longjmp(done,1);default:assert(0);}break;
case 7:/* mismatched GUID -> no native write */if(phase++==0){press(0x22);break;}assert(changes==0&&!preference);longjmp(done,1);default:assert(0);}}
struct imp{const char*n;void*p;};
#define I(x) {#x,(void*)x}
static struct imp imports[]={I(scriptRegister),I(scriptUnregister),I(scriptWait),I(keyboardHandlerRegister),I(keyboardHandlerUnregister),I(unloadHandlerRegister),I(getHookVersion),I(getGameVersion),I(getFlowState),I(flowRun),I(autosaveRunning),I(nativeExists),I(nativeInit),I(nativePush64),I(nativeCall),I(logLine),I(showNotification),I(getLogPath),I(GetTickCount64),I(MultiByteToWideChar),I(GetPrivateProfileIntW),I(WritePrivateProfileStringW)};
static uint16_t u16(const void*p){uint16_t v;memcpy(&v,p,2);return v;}static uint32_t u32(const void*p){uint32_t v;memcpy(&v,p,4);return v;}static uint64_t u64(const void*p){uint64_t v;memcpy(&v,p,8);return v;}static void put64(void*p,uint64_t v){memcpy(p,&v,8);}static void*resolve(const char*n){for(size_t i=0;i<sizeof(imports)/sizeof(*imports);i++)if(!strcmp(imports[i].n,n))return imports[i].p;fprintf(stderr,"missing %s\n",n);abort();}
static Entry load_pe(const unsigned char*file,size_t len,unsigned char**mapped,size_t*image_size){assert(len>256&&u16(file)==0x5a4d);const unsigned char*pe=file+u32(file+0x3c);assert(u32(pe)==0x4550&&u16(pe+4)==0x8664);const unsigned char*o=pe+24;assert(u16(o)==0x20b);uint64_t base=u64(o+24);size_t sz=u32(o+56);unsigned char*m=mmap(NULL,sz,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(m!=MAP_FAILED);*mapped=m;*image_size=sz;memcpy(m,file,u32(o+60));const unsigned char*s=o+u16(pe+20);for(unsigned i=0;i<u16(pe+6);i++,s+=40){uint32_t va=u32(s+12),raw=u32(s+16),off=u32(s+20);if(off&&raw){assert((uint64_t)off+raw<=len&&(uint64_t)va+raw<=sz);memcpy(m+va,file+off,raw);}}
 uint32_t rr=u32(o+112+5*8),rs=u32(o+116+5*8);for(uint32_t j=0;j<rs;){uint32_t page=u32(m+rr+j),block=u32(m+rr+j+4);assert(block>=8&&j+block<=rs);for(uint32_t k=8;k<block;k+=2){uint16_t r=u16(m+rr+j+k);if(!r)continue;assert((r>>12)==10);unsigned char*p=m+page+(r&4095);put64(p,u64(p)+(uint64_t)m-base);}j+=block;}
 uint32_t ir=u32(o+112+8);unsigned char*d=m+ir;int dlls=0;for(;u32(d);d+=20){const char*dll=(char*)m+u32(d+12);assert(!strcmp(dll,"ViceHook.dll")||!strcmp(dll,"KERNEL32.dll"));dlls++;uint32_t ilt=u32(d),iat=u32(d+16);for(unsigned i=0;u64(m+ilt+i*8);i++){uint64_t hr=u64(m+ilt+i*8);assert(hr<sz);put64(m+iat+i*8,(uint64_t)resolve((char*)m+hr+2));}}assert(dlls==2);return (Entry)(m+u32(o+16));}
int main(void){FILE*f=fopen("AfterTheFinale.asi","rb");assert(f);fseek(f,0,SEEK_END);size_t len=ftell(f);rewind(f);unsigned char*b=malloc(len);assert(fread(b,1,len,f)==len);fclose(f);for(mode=0;mode<8;mode++){phase=changes=unregistered=saving=mission=writes=0;context=0x5678;node_present=on=1;clock_ms=100;preference=(mode==1||mode==2||mode==3||mode==5);script=unload=0;key=0;unsigned char*m;size_t sz;Entry entry=load_pe(b,len,&m,&sz);assert(entry(m,1,0)&&script);if(!setjmp(done))script();assert(entry(m,0,0)&&unregistered==1);munmap(m,sz);printf("PASS actual PE machine code scenario %d\n",mode);}free(b);puts("All 8 PE mock scenarios passed; no GTA VI live test.");}
