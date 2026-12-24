/* After the Finale 0.3.0-alpha. Native Windows x64 ViceHook plugin.
 * Target: Xbox Series 1.0.2.1 / ViceHook 0.29.2.
 * Runtime content availability only, no save edits, no story completion calls.
 */
#include <stdint.h>
#include <stddef.h>
#if defined(_MSC_VER)
#define MS
#else
#define MS __attribute__((ms_abi))
#endif
#define API extern
#define NODE 0xF729F426u
#define GUID_A 0x4D0E3FF1A1FCBC11ULL
#define GUID_B 0x468A8EEBA39C6198ULL
#define GET_ENABLED 0x4EF42D5028285F5FULL
#define SET_ENABLED 0x7467DC6EF5A16C74ULL
#define GAME_VERSION 1794606036u
#define HOOK_VERSION 0x001D02u
#define VK_PRIOR 0x21u
#define VK_NEXT 0x22u
#define POLL_MS 5000ULL

typedef struct {int running,ticking,busy,activeNodes;} Flow;
typedef void (MS *ScriptFn)(void);
typedef void (MS *KeyFn)(uint32_t,uint16_t,uint8_t,int,int,int,int);
API void MS scriptRegister(void*,ScriptFn);
API void MS scriptUnregister(void*);
API void MS scriptWait(uint32_t);
API void MS keyboardHandlerRegister(KeyFn);
API void MS keyboardHandlerUnregister(KeyFn);
API void MS unloadHandlerRegister(void*,ScriptFn);
API uint32_t MS getHookVersion(void);
API uint32_t MS getGameVersion(void);
API int MS getFlowState(Flow*);
API int MS flowRun(const char*,char*,int);
API int MS autosaveRunning(void);
API int MS nativeExists(uint64_t);
API void MS nativeInit(uint64_t);
API void MS nativePush64(uint64_t);
API uint64_t* MS nativeCall(void);
API void MS logLine(const char*);
API void MS showNotification(const char*);
API int MS getLogPath(char*,int);
/* Kernel32 imports; wide INI API avoids encoding issues on non-ASCII paths. */
API uint64_t MS GetTickCount64(void);
API int MS MultiByteToWideChar(uint32_t,uint32_t,const char*,int,uint16_t*,int);
API uint32_t MS GetPrivateProfileIntW(const uint16_t*,const uint16_t*,int,const uint16_t*);
API int MS WritePrivateProfileStringW(const uint16_t*,const uint16_t*,const uint16_t*,const uint16_t*);

typedef struct {uint64_t a,b,runner,state;} Target;
static void *module;
static int hooked,pending,locked,desired,config_ok;
static int held_up,held_down;
static uint64_t next_poll;
static Target owned;
static char out[4096],log_path[4096];
static uint16_t ini_path[2048];
static const uint16_t ini_name[]={ 'A','f','t','e','r','T','h','e','F','i','n','a','l','e','.','i','n','i',0 };
static const uint16_t ini_section[]={'G','e','n','e','r','a','l',0};
static const uint16_t ini_key[]={'E','n','a','b','l','e','d',0};
static const uint16_t one[]={'1',0},zero[]={'0',0};
static void tell(const char*s){logLine(s);showNotification(s);}
static void report(const char*s,int loud){if(loud)tell(s);}
static void init_config(void){
 int n=getLogPath(log_path,(int)sizeof(log_path));if(n<=0||n>=(int)sizeof(log_path))return;
 log_path[sizeof(log_path)-1]=0;
 int w=MultiByteToWideChar(65001,8,log_path,-1,ini_path,(int)(sizeof(ini_path)/sizeof(*ini_path)));
 if(w<=1)return;
 int last=-1;for(int i=0;i<w-1;i++)if(ini_path[i]=='\\'||ini_path[i]=='/')last=i;
 if(last<0||(size_t)(last+1)+sizeof(ini_name)/sizeof(*ini_name)>sizeof(ini_path)/sizeof(*ini_path))return;
 for(size_t i=0;i<sizeof(ini_name)/sizeof(*ini_name);i++)ini_path[last+1+i]=ini_name[i];
 config_ok=1;desired=GetPrivateProfileIntW(ini_section,ini_key,0,ini_path)==1;
}
static void persist(void){
 if(!config_ok||!WritePrivateProfileStringW(ini_section,ini_key,desired?one:zero,ini_path))
  tell("[After the Finale] Could not save preference; session only.");
}
static unsigned char hex_digit(char c){if(c>='0'&&c<='9')return (unsigned char)(c-'0');if(c>='A'&&c<='F')return (unsigned char)(c-'A'+10);if(c>='a'&&c<='f')return (unsigned char)(c-'a'+10);return 255;}
static const char*find(const char*s,const char*p){if(!s||!p)return 0;for(;*s;s++){const char*a=s,*b=p;while(*a&&*b&&*a==*b){a++;b++;}if(!*b)return a;}return 0;}
static int parse64(const char*s,uint64_t*v){uint64_t n=0;unsigned count=0;if(!s)return 0;if(s[0]=='0'&&(s[1]=='x'||s[1]=='X'))s+=2;while(*s&&hex_digit(*s)!=255){if(count++==16)return 0;n=(n<<4)|hex_digit(*s++);}if(!count)return 0;*v=n;return 1;}
static int parse_guid(const char*s,Target*t){if(!s)return 0;t->a=t->b=0;for(unsigned i=0;i<16;i++){if(!s[0]||!s[1])return 0;unsigned x=hex_digit(s[0]),y=hex_digit(s[1]);if(x>15||y>15)return 0;uint64_t b=(uint64_t)(x*16+y);s+=2;if(i<8)t->a|=b<<(8*i);else t->b|=b<<(8*(i-8));}return hex_digit(*s)==255&&t->a==GUID_A&&t->b==GUID_B;}
static int idle(int loud){Flow f={0,0,0,0};if(getHookVersion()!=HOOK_VERSION||getGameVersion()!=GAME_VERSION)return 0;if(!getFlowState(&f)||!f.running||!f.ticking||f.busy){report("[After the Finale] Story not idle; retry in free roam.",loud);return 0;}if(autosaveRunning()!=0){report("[After the Finale] Save busy or unknown.",loud);return 0;}return 1;}
static int inspect_pending(Target*t,int loud){uint64_t node=0,deferred=0;out[0]=0;out[sizeof(out)-1]=0;if(!flowRun("guid F729F426",out,(int)sizeof(out))){report("[After the Finale] Target unavailable.",loud);return 0;}out[sizeof(out)-1]=0;const char*r=find(out,"\nrunner 0x");if(!r||!parse64(r,&t->runner)||!parse64(find(r,"  state "),&t->state)||!t->runner||!t->state||!parse64(find(out,"node 0x"),&node)||node!=NODE||!parse_guid(find(out,"content GUID "),t)||!find(out," type 0x5CCD7730 (codes 0..1)")||!find(out," result 0  listening 1  deferred ")||!parse64(find(out,"deferred "),&deferred)||!deferred){if(loud)logLine(out);report("[After the Finale] Pending node validation failed.",loud);return 0;}return 1;}
static int same(const Target*a,const Target*b){return a->a==b->a&&a->b==b->b&&a->runner==b->runner&&a->state==b->state;}
static int enabled(void){if(!nativeExists(GET_ENABLED))return -1;nativeInit(GET_ENABLED);nativePush64(GUID_A);nativePush64(GUID_B);uint64_t*r=nativeCall();if(!r||(uint32_t)*r>1)return -1;return (int)(uint32_t)*r;}
static void set_enabled(int on){nativeInit(SET_ENABLED);nativePush64(GUID_A);nativePush64(GUID_B);nativePush64((uint64_t)(on!=0));(void)nativeCall();}
/* Polling is silent unless really reapplying. Check flow/save first, and revalidate the
 * exact active node and GUID before any write. Never reapply during an active mission. */
static int apply(int loud){Target t;if(!idle(loud))return 0;int v=enabled();if(v==0){if(loud)tell("[After the Finale] Entry already off; auto block enabled.");return 2;}if(v!=1||!nativeExists(SET_ENABLED)){report("[After the Finale] Native unavailable; no change.",loud);return 0;}if(!inspect_pending(&t,loud))return 0;
 owned=t;locked=1;set_enabled(0);v=enabled();if(v==0){if(loud)tell("[After the Finale] AG disabled. Auto-block ON.");else logLine("[After the Finale] AG re-disabled after game reactivation.");return 1;}if(v==1)locked=0;report("[After the Finale] Disable unconfirmed; check log.",loud);return 0;}
/* Only restore our own write and only in the same live story context. A newly
 * loaded save never gets an enable write just because the old context was locked. */
static int restore(int loud){if(!locked)return 1;Target t;if(!idle(loud))return 0;if(!inspect_pending(&t,loud)){report("[After the Finale] Restore refused: no validated target.",loud);return 0;}if(!same(&t,&owned)){locked=0;report("[After the Finale] Story changed; previous lock not restored into new save.",loud);return 1;}int v=enabled();if(v<0||!nativeExists(SET_ENABLED)){report("[After the Finale] Restore unavailable; do not save.",loud);return 0;}if(v==0)set_enabled(1);if(enabled()!=1){report("[After the Finale] Restore unconfirmed; retry.",loud);return 0;}locked=0;if(loud)tell("[After the Finale] Entry restored.");return 1;}
static void probe(void){if(!idle(1))return;Target t;if(!inspect_pending(&t,1))return;int v=enabled();if(v<0)tell("[After the Finale] Native read unavailable.");else if(v)tell(desired?"[After the Finale] Target enabled; auto-block pending.":"[After the Finale] Target enabled; auto-block OFF.");else tell(desired?"[After the Finale] Target disabled; auto-block ON.":"[After the Finale] Target disabled; auto-block OFF.");}
static void toggle(void){if(desired){/* Disable preference even if restore has to wait; no further auto writes. */desired=0;persist();if(!restore(1)){tell("[After the Finale] Auto-block OFF; Page Down retries restore.");}else tell("[After the Finale] Auto-block OFF.");return;}if(locked){/* Failed previous restore: never re-arm over it. */if(restore(1))tell("[After the Finale] Auto-block OFF.");return;}
 /* The user explicitly arms the mod; require an idle, valid pending target and an
  * enabled content record before persisting, avoiding earlier chapter saves. */
 Target t;if(!idle(1)||!inspect_pending(&t,1))return;if(enabled()!=1||!nativeExists(SET_ENABLED)){tell("[After the Finale] Target not enabled; no change.");return;}
 owned=t;locked=1;set_enabled(0);int v=enabled();if(v!=0){if(v==1)locked=0;tell("[After the Finale] Disable unconfirmed; auto-block not armed.");return;}
 desired=1;persist();next_poll=GetTickCount64()+POLL_MS;tell("[After the Finale] AG disabled. Auto-block ON.");}
static void MS keys(uint32_t k,uint16_t rep,uint8_t scan,int ext,int alt,int down_before,int up_now){(void)rep;(void)scan;(void)ext;int*h=k==VK_PRIOR?&held_up:k==VK_NEXT?&held_down:0;if(!h)return;if(up_now){*h=0;return;}if(!alt&&!down_before&&!*h){*h=1;pending=k==VK_PRIOR?1:2;}}
static void MS on_unload(void){if(locked)(void)restore(0);/* Leave the user's preference intact. */}
static void MS run(void){if(getHookVersion()!=HOOK_VERSION||getGameVersion()!=GAME_VERSION){logLine("[After the Finale] Unsupported build/version. Disabled.");for(;;)scriptWait(1000);}init_config();keyboardHandlerRegister(keys);hooked=1;unloadHandlerRegister(module,on_unload);next_poll=GetTickCount64()+2000;logLine(desired?"[After the Finale] 0.3.0-alpha; saved auto-block ON.":"[After the Finale] 0.3.0-alpha; auto-block OFF by default.");for(;;){int action=pending;pending=0;if(action==1)probe();else if(action==2)toggle();uint64_t now=GetTickCount64();if(desired&&now>=next_poll){next_poll=now+POLL_MS;(void)apply(0);}scriptWait(0);}}
int MS DllMain(void*m,uint32_t reason,void*reserved){if(reason==1){module=m;scriptRegister(m,run);}else if(reason==0&&!reserved){if(hooked)keyboardHandlerUnregister(keys);scriptUnregister(m);}return 1;}
