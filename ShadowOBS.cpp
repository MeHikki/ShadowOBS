#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <filesystem>
#include <string>
#include <thread>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <algorithm>
#pragma comment(lib,"user32")
#pragma comment(lib,"shell32")
#pragma comment(lib,"ole32")
#pragma comment(lib,"gdi32")
#pragma comment(lib,"dwmapi")
#pragma comment(lib,"version")
using S=std::wstring;
namespace fs=std::filesystem;
using P=fs::path;
using V=void*;
extern "C" {
void obs_frontend_add_tools_menu_item(const char*,void(*)(V),V);
void obs_frontend_add_event_callback(void(*)(int,V),V);
void obs_frontend_remove_event_callback(void(*)(int,V),V);
char* obs_frontend_get_last_replay();
void bfree(V);
bool obs_frontend_replay_buffer_active();
void obs_frontend_replay_buffer_start();
void obs_frontend_replay_buffer_stop();
void obs_frontend_replay_buffer_save();
V obs_frontend_get_profile_config();
long long config_get_int(V,const char*,const char*);
const char* config_get_string(V,const char*,const char*);
void blog(int,const char*,...);
}
#define API extern "C" __declspec(dllexport)
API unsigned obs_module_ver(){return 33u<<24;}
API void obs_module_set_pointer(V){}
API const char* obs_module_name(){return "ShadowOBS";}
API const char* obs_module_description(){return "Replay buffer organizer for Windows";}
P ini,root,last;
S read(const wchar_t* section,const wchar_t* key,const wchar_t* def=L""){
 wchar_t buf[4096];GetPrivateProfileStringW(section,key,def,buf,4096,ini.c_str());return buf;
}
S clean(S s){
 for(auto& c:s)if(c<32||wcschr(L"<>:\"/\\|?*",c))c=L'_';
 if(s.size()>72)s.resize(72);
 while(!s.empty()&&(s.back()==L'.'||s.back()==L' '||IS_HIGH_SURROGATE(s.back())))s.pop_back();
 if(s.empty())return L"Desktop";
 S base=s.substr(0,s.find(L'.'));CharUpperBuffW(base.data(),(DWORD)base.size());
 if(base==L"CON"||base==L"PRN"||base==L"AUX"||base==L"NUL"||base.starts_with(L"COM")&&base.size()==4||base.starts_with(L"LPT")&&base.size()==4)s=L"_"+s;
 return s;
}
S product(P file){
 DWORD n=GetFileVersionInfoSizeW(file.c_str(),nullptr);
 if(!n||n>4194304)return {};
 std::string buf(n,0);V v;UINT len;
 if(!GetFileVersionInfoW(file.c_str(),0,n,buf.data())||!VerQueryValueW(buf.data(),L"\\VarFileInfo\\Translation",&v,&len)||len<4)return {};
 auto t=(WORD*)v;wchar_t key[100];swprintf_s(key,L"\\StringFileInfo\\%04x%04x\\ProductName",t[0],t[1]);
 if(VerQueryValueW(buf.data(),key,&v,&len)&&len>1)return (wchar_t*)v;
 return {};
}
S category=L"Desktop";
void foreground(){
 HWND h=GetForegroundWindow();DWORD pid=0;GetWindowThreadProcessId(h,&pid);
 if(!pid||pid==GetCurrentProcessId())return;
 static HWND prev;static DWORD oldPid;static bool oldFull;static ULONGLONG until;
 RECT r{};MONITORINFO m{sizeof(m)};
 GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&m);
 auto b=m.rcMonitor;
 bool full=GetWindowRect(h,&r)&&r.left<=b.left&&r.top<=b.top&&r.right>=b.right&&r.bottom>=b.bottom;
 if(prev==h&&pid==oldPid&&full==oldFull&&GetTickCount64()<until)return;
 prev=h;oldPid=pid;oldFull=full;until=GetTickCount64()+3000;
 category=L"Desktop";
 HANDLE proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
 if(!proc)return;
 wchar_t path[4096];DWORD n=4096;bool ok=QueryFullProcessImageNameW(proc,0,path,&n);CloseHandle(proc);
 if(!ok)return;
 P exe(path);S name=exe.filename();CharLowerBuffW(name.data(),(DWORD)name.size());
 S alias=read(L"Games",name.c_str());
 if(!alias.empty()){category=clean(alias);return;}
 S skip=L"|explorer.exe|chrome.exe|firefox.exe|msedge.exe|opera.exe|brave.exe|discord.exe|vlc.exe|steam.exe|applicationframehost.exe|";
 if(skip.find(L"|"+name+L"|")!=S::npos)return;
 S dir=path;CharLowerBuffW(dir.data(),(DWORD)dir.size());
 if(!full&&dir.find(L"\\steamapps\\common\\")==S::npos&&dir.find(L"\\epic games\\")==S::npos)return;
 S title=product(exe);
 if(title.empty()||title.starts_with(L"Unreal Engine"))title=exe.stem();
 category=clean(title);
}
struct Job{P src,dir;S game,stamp;};
DWORD transfer(const Job& j){
 std::error_code ec;fs::create_directories(j.dir,ec);if(ec)return ec.value();
 for(int i=0;i<1000;i++){
 P dst=j.dir/(j.game+L" "+j.stamp+(i?L" ("+std::to_wstring(i)+L")":L"")+j.src.extension().wstring());
 if(MoveFileExW(j.src.c_str(),dst.c_str(),MOVEFILE_COPY_ALLOWED|MOVEFILE_WRITE_THROUGH))return 0;
 DWORD e=GetLastError();if(e!=ERROR_ALREADY_EXISTS&&e!=ERROR_FILE_EXISTS)return e;
 }
 return ERROR_FILE_EXISTS;
}
std::mutex mu;std::condition_variable cv;std::deque<Job> jobs;
bool done=false;std::thread worker;S status=L"Ожидание повтора";
extern HWND win;void run(){
 std::unique_lock lock(mu);
 for(;;){
 cv.wait(lock,[]{return done||!jobs.empty();});
 if(jobs.empty())return;
 Job j=jobs.front();jobs.pop_front();lock.unlock();
 DWORD e=0;
 for(int k=0;k<12;k++){
 e=transfer(j);if(!e|| (e!=32&&e!=5&&e!=2))break;Sleep(250);
 }
 if(e)blog(100,"[ShadowOBS] Move failed (%lu): %s",e,j.src.u8string().c_str());
 if(!e)PostMessageW(win,WM_APP+3,0,0);
 lock.lock();status=e?L"Ошибка "+std::to_wstring(e)+L". Проверьте исходную папку OBS":L"Сохранено в "+j.dir.filename().wstring()+L" • "+j.stamp;
 }
}
P replay(){
 char* s=obs_frontend_get_last_replay();if(!s)return {};
 P p=fs::u8path(s);bfree(s);return p;
}
void check(){
 P p=replay();if(p.empty()||p==last)return;
 last=p;
 SYSTEMTIME t;GetLocalTime(&t);wchar_t stamp[40];
 swprintf_s(stamp,L"%04d-%02d-%02d %02d-%02d-%02d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
 P dir=root/category;
 if(read(L"Options",L"ByDate")==L"1")dir/=S(stamp,10);
 std::lock_guard lock(mu);jobs.push_back({p,dir,category,stamp});cv.notify_one();
}

#include "panel.inl"

