// Nucleos fake: proxy de dwmapi.dll que informa N nucleos SOMENTE ao processo do jogo.
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "names.h"
#include "MinHook.h"
typedef SYSTEM_LOGICAL_PROCESSOR_INFORMATION LPI;
typedef SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX LPX;
void *px_table[NN+NO];
static HRESULT WINAPI missing(void){return E_NOTIMPL;}
static WCHAR logp[MAX_PATH], inip[MAX_PATH];
static DWORD N=4, L, C; static KAFFINITY realm, fakem;
static BYTE *lp; static DWORD lplen; static BYTE *lx; static DWORD lxlen;

static void logf_(const char*f,...){
  char b[512];va_list a;va_start(a,f);int n=vsnprintf(b,sizeof b-2,f,a);va_end(a);
  if(n<0||n>(int)sizeof b-3)n=sizeof b-3; b[n]='\r';b[n+1]='\n';
  HANDLE h=CreateFileW(logp,FILE_APPEND_DATA,3,0,OPEN_ALWAYS,128,0);DWORD w;
  if(h!=INVALID_HANDLE_VALUE){WriteFile(h,b,n+2,&w,0);CloseHandle(h);}
}
static volatile LONG ready;
#define ONCE(n) do{if(!ready)break;static LONG o;if(!InterlockedExchange(&o,1)){DWORD e=GetLastError();logf_("jogo consultou: %s",n);SetLastError(e);}}while(0)
static KAFFINITY fold(KAFFINITY m){KAFFINITY r=0;for(DWORD i=0;i<64;i++)if(m>>i&1)r|=(KAFFINITY)1<<(i<L?i:i<N?i%L:i);return r;}
static KAFFINITY widen(KAFFINITY m){return m==realm?fakem:m;}

// Win32 (kernelbase) e, se separado, kernel32: indice 0/1
#define DEF(r,name,args) typedef r (WINAPI*T_##name) args; static T_##name o_##name[2];
DEF(void,GetSystemInfo,(LPSYSTEM_INFO)) DEF(void,GetNativeSystemInfo,(LPSYSTEM_INFO))
DEF(BOOL,GetLogicalProcessorInformation,(LPI*,PDWORD))
DEF(BOOL,GetLogicalProcessorInformationEx,(LOGICAL_PROCESSOR_RELATIONSHIP,LPX*,PDWORD))
DEF(DWORD,GetActiveProcessorCount,(WORD)) DEF(DWORD,GetMaximumProcessorCount,(WORD))
DEF(BOOL,GetProcessAffinityMask,(HANDLE,PDWORD_PTR,PDWORD_PTR))
DEF(BOOL,SetProcessAffinityMask,(HANDLE,DWORD_PTR)) DEF(DWORD_PTR,SetThreadAffinityMask,(HANDLE,DWORD_PTR))
DEF(BOOL,SetThreadGroupAffinity,(HANDLE,const GROUP_AFFINITY*,GROUP_AFFINITY*))
DEF(DWORD,SetThreadIdealProcessor,(HANDLE,DWORD))
DEF(BOOL,SetThreadIdealProcessorEx,(HANDLE,PPROCESSOR_NUMBER,PPROCESSOR_NUMBER))

static void fixsi(LPSYSTEM_INFO s){s->dwNumberOfProcessors=N;s->dwActiveProcessorMask=fakem;}
static BOOL give(void*b,PDWORD l,const void*s,DWORD n){
  if(!l){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
  if(!b||*l<n){*l=n;SetLastError(ERROR_INSUFFICIENT_BUFFER);return FALSE;}
  memcpy(b,s,n);*l=n;return TRUE;}
static BOOL glpx(T_GetLogicalProcessorInformationEx o,LOGICAL_PROCESSOR_RELATIONSHIP r,LPX*b,PDWORD l){
  if(r!=RelationAll&&(DWORD)r>4)return o(r,b,l);
  if(r==RelationAll)return give(b,l,lx,lxlen);
  BYTE*t=HeapAlloc(GetProcessHeap(),0,lxlen);DWORD n=0;
  if(!t){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
  for(DWORD p=0;p<lxlen;){LPX*x=(LPX*)(lx+p);if(x->Relationship==r){memcpy(t+n,x,x->Size);n+=x->Size;}p+=x->Size;}
  BOOL k=n?give(b,l,t,n):o(r,b,l);DWORD e=GetLastError();HeapFree(GetProcessHeap(),0,t);SetLastError(e);return k;}

#define BODY(I) \
static void WINAPI h_GetSystemInfo##I(LPSYSTEM_INFO s){ONCE("GetSystemInfo");o_GetSystemInfo[I](s);fixsi(s);}\
static void WINAPI h_GetNativeSystemInfo##I(LPSYSTEM_INFO s){ONCE("GetNativeSystemInfo");o_GetNativeSystemInfo[I](s);fixsi(s);}\
static BOOL WINAPI h_GetLogicalProcessorInformation##I(LPI*b,PDWORD l){ONCE("GetLogicalProcessorInformation");return give(b,l,lp,lplen);}\
static BOOL WINAPI h_GetLogicalProcessorInformationEx##I(LOGICAL_PROCESSOR_RELATIONSHIP r,LPX*b,PDWORD l){ONCE("GetLogicalProcessorInformationEx");return glpx(o_GetLogicalProcessorInformationEx[I],r,b,l);}\
static DWORD WINAPI h_GetActiveProcessorCount##I(WORD g){ONCE("GetActiveProcessorCount");return g==0||g==0xffff?N:o_GetActiveProcessorCount[I](g);}\
static DWORD WINAPI h_GetMaximumProcessorCount##I(WORD g){DWORD r=o_GetMaximumProcessorCount[I](g);return (g==0||g==0xffff)&&r<N?N:r;}\
static BOOL WINAPI h_GetProcessAffinityMask##I(HANDLE p,PDWORD_PTR a,PDWORD_PTR s){ONCE("GetProcessAffinityMask");BOOL r=o_GetProcessAffinityMask[I](p,a,s);if(r){*a=widen(*a);*s=widen(*s);}return r;}\
static BOOL WINAPI h_SetProcessAffinityMask##I(HANDLE p,DWORD_PTR m){return o_SetProcessAffinityMask[I](p,fold(m));}\
static DWORD_PTR WINAPI h_SetThreadAffinityMask##I(HANDLE t,DWORD_PTR m){ONCE("SetThreadAffinityMask");return widen(o_SetThreadAffinityMask[I](t,fold(m)));}\
static BOOL WINAPI h_SetThreadGroupAffinity##I(HANDLE t,const GROUP_AFFINITY*g,GROUP_AFFINITY*p){GROUP_AFFINITY x;if(g){x=*g;if(!x.Group)x.Mask=fold(x.Mask);g=&x;}BOOL r=o_SetThreadGroupAffinity[I](t,g,p);if(r&&p&&!p->Group)p->Mask=widen(p->Mask);return r;}\
static DWORD WINAPI h_SetThreadIdealProcessor##I(HANDLE t,DWORD i){return o_SetThreadIdealProcessor[I](t,i>=L&&i<N?i%L:i);}\
static BOOL WINAPI h_SetThreadIdealProcessorEx##I(HANDLE t,PPROCESSOR_NUMBER n,PPROCESSOR_NUMBER p){PROCESSOR_NUMBER x;if(n){x=*n;if(!x.Group&&x.Number>=L&&x.Number<N)x.Number%=L;n=&x;}return o_SetThreadIdealProcessorEx[I](t,n,p);}
BODY(0) BODY(1)

static int build(void){
  DWORD n=0;SYSTEM_INFO si;GetNativeSystemInfo(&si);L=si.dwNumberOfProcessors;realm=si.dwActiveProcessorMask;
  if(!L||L>64||GetActiveProcessorGroupCount()>1)return 0;
  GetLogicalProcessorInformation(0,&n);BYTE*a=calloc(1,n+1);if(!GetLogicalProcessorInformation((LPI*)a,&n))return 0;
  LPI*r=(LPI*)a;DWORD c=n/sizeof(LPI);C=0;for(DWORD i=0;i<c;i++)C+=r[i].Relationship==RelationProcessorCore;
  if(!C||C>=N)return 0;
  if(L>N)N=L; // nunca esconder threads reais
  fakem=N==64?~(KAFFINITY)0:((KAFFINITY)1<<N)-1;
  lp=calloc(N+1,n);LPI*w=(LPI*)lp;DWORD k=0;KAFFINITY c0=0;
  for(DWORD i=0;i<c;i++)if(r[i].Relationship==RelationProcessorCore){c0=r[i].ProcessorMask;break;}
  for(DWORD i=0;i<N;i++){w[k].Relationship=RelationProcessorCore;w[k++].ProcessorMask=(KAFFINITY)1<<i;}
  for(DWORD i=0;i<c;i++){LPI q=r[i];if(q.Relationship==RelationProcessorCore)continue;
    if(q.Relationship==RelationCache&&q.ProcessorMask!=realm){ // cache privado: 1 por nucleo fake
      if(q.ProcessorMask==c0)for(DWORD j=0;j<N;j++){q.ProcessorMask=(KAFFINITY)1<<j;w[k++]=q;}
      continue;}
    q.ProcessorMask=widen(q.ProcessorMask);w[k++]=q;}
  lplen=k*sizeof(LPI);
  n=0;GetLogicalProcessorInformationEx(RelationAll,0,&n);a=calloc(1,n+1);if(!GetLogicalProcessorInformationEx(RelationAll,(LPX*)a,&n))return 0;
  lx=calloc(N+1,n);k=0;int done=0;
  for(DWORD p=0;p<n;){LPX*x=(LPX*)(a+p);p+=x->Size;LPX*o=(LPX*)(lx+k);
    if(x->Relationship==RelationProcessorCore){if(done)continue;done=1;
      for(DWORD j=0;j<N;j++){o=(LPX*)(lx+k);memcpy(o,x,x->Size);o->Processor.Flags=0;o->Processor.GroupMask[0].Mask=(KAFFINITY)1<<j;k+=x->Size;}continue;}
    if(x->Relationship==RelationCache&&x->Cache.GroupMask.Mask!=realm){
      if(x->Cache.GroupMask.Mask==c0)for(DWORD j=0;j<N;j++){o=(LPX*)(lx+k);memcpy(o,x,x->Size);o->Cache.GroupMask.Mask=(KAFFINITY)1<<j;k+=x->Size;}
      continue;}
    memcpy(o,x,x->Size);
    if(x->Relationship==RelationCache)o->Cache.GroupMask.Mask=fakem;
    else if(x->Relationship==RelationNumaNode)o->NumaNode.GroupMask.Mask=widen(o->NumaNode.GroupMask.Mask);
    else if(x->Relationship==RelationProcessorPackage)o->Processor.GroupMask[0].Mask=widen(o->Processor.GroupMask[0].Mask);
    else if(x->Relationship==RelationGroup){PROCESSOR_GROUP_INFO*g=o->Group.GroupInfo;g->ActiveProcessorCount=N;g->ActiveProcessorMask=fakem;if(g->MaximumProcessorCount<N)g->MaximumProcessorCount=N;}
    else if((DWORD)x->Relationship>4)continue; // Die/Module do Win11: omitidos
    k+=x->Size;}
  lxlen=k;return 1;}

static void hook(const char*n,void*h0,void*h1,void**o){
  void*a=GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),n),*b=GetProcAddress(GetModuleHandleW(L"kernel32.dll"),n);
  int ra=-9,rb=-9;
  if(a){ra=MH_CreateHook(a,h0,&o[0]);if(!ra)ra=MH_EnableHook(a);}
  if(b&&b!=a){rb=MH_CreateHook(b,h1,&o[1]);if(!rb)rb=MH_EnableHook(b);}
  if(ra&&rb)logf_("FALHA ao instalar hook em %s (%d/%d)",n,ra,rb);}
#define H(n) hook(#n,h_##n##0,h_##n##1,(void**)o_##n)

// ---- camada ntdll ----
typedef LONG NTS;
typedef NTS (WINAPI*T_QSI)(ULONG,void*,ULONG,ULONG*);
typedef NTS (WINAPI*T_QSX)(ULONG,void*,ULONG,void*,ULONG,ULONG*);
typedef NTS (WINAPI*T_SIT)(HANDLE,ULONG,void*,ULONG);
typedef NTS (WINAPI*T_QIP)(HANDLE,ULONG,void*,ULONG,ULONG*);
static T_QSI o_qsi,o_rtl;static T_QSX o_qsx;static T_SIT o_sit,o_sip;static T_QIP o_qip;
#define MISMATCH ((NTS)0xC0000004)
static NTS ntgive(void*b,ULONG l,ULONG*r,const void*s,ULONG n){if(r)*r=n;if(!b||l<n)return MISMATCH;memcpy(b,s,n);return 0;}
static NTS qsi(T_QSI o,ULONG c,void*b,ULONG l,ULONG*r){
  if(c==73){ONCE("ntdll: SystemLogicalProcessorInformation");return ntgive(b,l,r,lp,lplen);}
  NTS s=o(c,b,l,r);
  if(s>=0&&b&&(c==0||c==62||c==114)&&l>=64){ONCE("ntdll: SystemBasicInformation");*(KAFFINITY*)((BYTE*)b+48)=fakem;((BYTE*)b)[56]=(BYTE)N;}
  if(s>=0&&b&&(c==1||c==63)&&l>=8&&((USHORT*)b)[3]<N)((USHORT*)b)[3]=(USHORT)N;
  return s;}
static NTS WINAPI h_qsi(ULONG c,void*b,ULONG l,ULONG*r){return qsi(o_qsi,c,b,l,r);}
static NTS WINAPI h_rtl(ULONG c,void*b,ULONG l,ULONG*r){return qsi(o_rtl,c,b,l,r);}
static NTS WINAPI h_qsx(ULONG c,void*q,ULONG ql,void*b,ULONG l,ULONG*r){
  if(c==73)return ntgive(b,l,r,lp,lplen);
  if(c==107&&q&&ql>=4){DWORD k=*(DWORD*)q;ONCE("ntdll: SystemLogicalProcessorInformationEx");
    if(k==0xffff)return ntgive(b,l,r,lx,lxlen);
    if(k<=4){ULONG n=0;
      for(DWORD p=0;p<lxlen;p+=((LPX*)(lx+p))->Size)if((DWORD)((LPX*)(lx+p))->Relationship==k)n+=((LPX*)(lx+p))->Size;
      if(n){if(r)*r=n;if(!b||l<n)return MISMATCH;BYTE*w=b;
        for(DWORD p=0;p<lxlen;p+=((LPX*)(lx+p))->Size){LPX*x=(LPX*)(lx+p);if((DWORD)x->Relationship==k){memcpy(w,x,x->Size);w+=x->Size;}}
        return 0;}}}
  return o_qsx(c,q,ql,b,l,r);}
static NTS WINAPI h_sit(HANDLE t,ULONG c,void*b,ULONG l){
  if(c==4&&b&&l>=8){KAFFINITY m=fold(*(KAFFINITY*)b);return o_sit(t,c,&m,l==8?l:8);}
  if(c==30&&b&&l==sizeof(GROUP_AFFINITY)){GROUP_AFFINITY g=*(GROUP_AFFINITY*)b;if(!g.Group)g.Mask=fold(g.Mask);return o_sit(t,c,&g,l);}
  if(c==13&&b&&l==4){DWORD i=*(DWORD*)b;if(i>=L&&i<N)i%=L;return o_sit(t,c,&i,l);}
  return o_sit(t,c,b,l);}
static NTS WINAPI h_sip(HANDLE p,ULONG c,void*b,ULONG l){
  if(c==21&&b&&l==8){KAFFINITY m=fold(*(KAFFINITY*)b);return o_sip(p,c,&m,l);}
  return o_sip(p,c,b,l);}
static NTS WINAPI h_qip(HANDLE p,ULONG c,void*b,ULONG l,ULONG*r){
  NTS s=o_qip(p,c,b,l,r);if(s>=0&&c==0&&b&&l>=48){KAFFINITY*m=(KAFFINITY*)((BYTE*)b+16);*m=widen(*m);}return s;}
static void hookn(const char*n,void*h,void**o){
  void*a=GetProcAddress(GetModuleHandleW(L"ntdll.dll"),n);int r=a?MH_CreateHook(a,h,o):-9;if(!r)r=MH_EnableHook(a);
  if(r&&strncmp(n,"Rtl",3))logf_("FALHA ao instalar hook ntdll em %s (%d)",n,r);}
static void ntinit(void){
  hookn("NtQuerySystemInformation",h_qsi,(void**)&o_qsi);hookn("RtlGetNativeSystemInformation",h_rtl,(void**)&o_rtl);
  hookn("NtQuerySystemInformationEx",h_qsx,(void**)&o_qsx);hookn("NtSetInformationThread",h_sit,(void**)&o_sit);
  hookn("NtSetInformationProcess",h_sip,(void**)&o_sip);hookn("NtQueryInformationProcess",h_qip,(void**)&o_qip);
  *(ULONG*)((BYTE*)__readgsqword(0x60)+0xB8)=N; // PEB.NumberOfProcessors
}

BOOL WINAPI DllMain(HINSTANCE m,DWORD why,LPVOID x){
  if(why!=DLL_PROCESS_ATTACH)return TRUE;
  DisableThreadLibraryCalls(m);
  WCHAR p[MAX_PATH];UINT n=GetSystemDirectoryW(p,MAX_PATH-20);wcscpy(p+n,L"\\dwmapi.dll");
  HMODULE r=LoadLibraryW(p);DWORD le=r?0:GetLastError();
  for(int i=0;i<NN+NO;i++){void*f=r?(void*)GetProcAddress(r,i<NN?px_names[i]:(LPCSTR)(ULONG_PTR)(O0+i-NN)):0;px_table[i]=f?f:(void*)missing;}
  GetModuleFileNameW(m,logp,MAX_PATH-20);wcscpy(wcsrchr(logp,'\\')+1,L"nucleos_fake.");wcscpy(inip,logp);wcscat(logp,L"log");wcscat(inip,L"ini");
  DeleteFileW(logp);
  UINT v=GetPrivateProfileIntW(L"cpu",L"nucleos",4,inip);N=v>=2&&v<=64?v:4;
  WCHAR e[MAX_PATH];GetModuleFileNameW(0,e,MAX_PATH);logf_("versao 2");logf_("processo: %ls | dwmapi real: %s (%lu)",e,r?"ok":"FALHOU",le);
  if(!build()){logf_("nada a fazer: %lu nucleos / %lu threads reais",C,L);return TRUE;}
  WCHAR s[8];_snwprintf(s,8,L"%lu",N);SetEnvironmentVariableW(L"NUMBER_OF_PROCESSORS",s);
  if(MH_Initialize()){logf_("FALHA MinHook");return TRUE;}
  H(GetSystemInfo);H(GetNativeSystemInfo);H(GetLogicalProcessorInformation);H(GetLogicalProcessorInformationEx);
  H(GetActiveProcessorCount);H(GetMaximumProcessorCount);H(GetProcessAffinityMask);H(SetProcessAffinityMask);
  H(SetThreadAffinityMask);H(SetThreadGroupAffinity);H(SetThreadIdealProcessor);H(SetThreadIdealProcessorEx);
  if(GetPrivateProfileIntW(L"cpu",L"ntdll",1,inip)){ntinit();logf_("camada ntdll: ativa");}
  logf_("real: %lu nucleos / %lu threads -> informado ao jogo: %lu nucleos fisicos / %lu threads",C,L,N,N);
  ready=1;return TRUE;}
