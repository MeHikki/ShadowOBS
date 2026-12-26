#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <cassert>
namespace fs=std::filesystem;
using P=fs::path;
using S=std::wstring;
bool valid(P root){
 if(!root.is_absolute()||root.wstring().starts_with(L"\\\\"))return false;
 for(auto path:{L"bin\\64bit\\obs64.exe",L"bin\\64bit\\obs.dll",L"bin\\64bit\\obs-frontend-api.dll"})
 if(!fs::is_regular_file(root/path))return false;
 return fs::is_directory(root/L"obs-plugins");
}
P locate(){
 wchar_t path[1024]{};DWORD len=sizeof(path);
 if(!RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\OBS Studio",nullptr,RRF_RT_REG_SZ,nullptr,path,&len)&&valid(path))return path;
 SHGetFolderPathW(nullptr,CSIDL_PROGRAM_FILES,nullptr,0,path);
 return P(path)/L"obs-studio";
}
bool running(){
 HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(h==INVALID_HANDLE_VALUE)return true;
 PROCESSENTRY32W e{sizeof(e)};bool found=false;
 for(BOOL ok=Process32FirstW(h,&e);ok;ok=Process32NextW(h,&e)){
 if(!_wcsicmp(e.szExeFile,L"obs64.exe")){found=true;break;}
 }
 CloseHandle(h);return found;
}
bool major33(P exe){
 DWORD n=GetFileVersionInfoSizeW(exe.c_str(),nullptr);if(!n)return false;
 std::vector<char> buf(n);VS_FIXEDFILEINFO* info=nullptr;UINT size;
 return GetFileVersionInfoW(exe.c_str(),0,n,buf.data())&&VerQueryValueW(buf.data(),L"\\",(void**)&info,&size)&&size>=sizeof(*info)&&HIWORD(info->dwFileVersionMS)==33;
}
void install(P root){
 if(!valid(root))throw L"Укажите корневую папку OBS Studio, например C:\\Program Files\\obs-studio.";
 if(!major33(root/L"bin/64bit/obs64.exe"))throw L"Эта сборка рассчитана на OBS Studio 33 x64.";
 if(running())throw L"Закройте OBS, в том числе в трее, и повторите установку.";
 P dir=root/L"obs-plugins/64bit",dst=dir/L"ShadowOBS.dll";
 fs::create_directories(dir);
 HRSRC res=FindResourceW(nullptr,MAKEINTRESOURCEW(101),RT_RCDATA);
 DWORD n=res?SizeofResource(nullptr,res):0;
 auto data=n?(const char*)LockResource(LoadResource(nullptr,res)):nullptr;
 if(!data)throw L"Ошибка чтения встроенного плагина.";
 auto same=[&](P file){
 if(!fs::exists(file)||fs::file_size(file)!=n)return false;
 std::vector<char> bytes(n);std::ifstream in(file,std::ios::binary);
 return in.read(bytes.data(),n)&&!memcmp(bytes.data(),data,n);
 };
 if(same(dst))return;
 P tmp=dir/(L"ShadowOBS-"+std::to_wstring(GetCurrentProcessId())+L".tmp");
 HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)throw L"Не удалось создать файл. Проверьте права на папку.";
 DWORD written=0;bool ok=WriteFile(h,data,n,&written,nullptr)&&written==n&&FlushFileBuffers(h);CloseHandle(h);
 try{
 if(!ok||!same(tmp))throw L"Ошибка проверки файла.";
 if(fs::exists(dst)){
 P bak=dir/L"ShadowOBS.dll.bak";
 for(int i=1;fs::exists(bak);++i)bak=dir/(L"ShadowOBS."+std::to_wstring(i)+L".bak");
 if(!CopyFileW(dst.c_str(),bak.c_str(),TRUE))throw L"Не удалось создать резервную копию.";
 }
 if(!MoveFileExW(tmp.c_str(),dst.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)||!same(dst))throw L"Не удалось установить DLL. Проверьте права доступа и закройте OBS.";
 }catch(...){DeleteFileW(tmp.c_str());throw;}
}
INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM key,LPARAM){
 try{
 if(msg==WM_INITDIALOG){SetDlgItemTextW(w,1001,locate().c_str());return TRUE;}
 if(msg==WM_CLOSE){EndDialog(w,1);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 switch(LOWORD(key)){
 case IDCANCEL:EndDialog(w,1);return TRUE;
 case 1002:{
 IFileOpenDialog* d=nullptr;
 if(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&d)))){
 d->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST);
 IShellItem* item=nullptr;
 if(SUCCEEDED(d->Show(w))&&SUCCEEDED(d->GetResult(&item))){
 PWSTR path=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))){SetDlgItemTextW(w,1001,path);CoTaskMemFree(path);}item->Release();}
 d->Release();}
 return TRUE;}
 case IDOK:{
 wchar_t path[4096];GetDlgItemTextW(w,1001,path,4096);install(path);
 MessageBoxW(w,L"ShadowOBS установлен. Запустите OBS и откройте Инструменты → ShadowOBS.",L"Готово",MB_OK|MB_ICONINFORMATION);EndDialog(w,0);return TRUE;}
 }
 }catch(const wchar_t* e){MessageBoxW(w,e,L"ShadowOBS",MB_ICONWARNING);}
 catch(...){MessageBoxW(w,L"Проверьте путь и права доступа.",L"ShadowOBS",MB_ICONERROR);}
 return FALSE;
}
#ifdef CHECK
int main(){
 P root=fs::current_path()/L"fixture";
 assert(!valid(root/L"bin"));install(root);P dst=root/L"obs-plugins/64bit/ShadowOBS.dll";
 assert(fs::file_size(dst)==fs::file_size(L"ShadowOBS.dll"));
 install(root);assert(!fs::exists(root/L"obs-plugins/64bit/ShadowOBS.dll.bak"));
 std::ofstream(dst,std::ios::binary)<<"old";install(root);
 assert(fs::file_size(root/L"obs-plugins/64bit/ShadowOBS.dll.bak")==3);puts("Setup tests passed");
}
#else
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int){
 SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);SetProcessDPIAware();
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 int ret=(int)DialogBoxW(h,MAKEINTRESOURCEW(102),nullptr,dialog);CoUninitialize();return ret;
}
#endif
