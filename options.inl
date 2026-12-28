#include <commdlg.h>
#include <mmsystem.h>
#pragma comment(lib,"comdlg32")
#pragma comment(lib,"winmm")
bool advanced=false,autoPending=false;
bool enabledOption(const wchar_t* name){return read(L"Options",name,L"1")!=L"0";}
bool saveOption(const wchar_t* name,const wchar_t* value){
 if(WritePrivateProfileStringW(L"Options",name,value,ini.c_str()))return true;
 MessageBoxW(win,L"Не удалось сохранить настройки.",L"ShadowOBS",MB_ICONERROR);return false;
}
void notifySound(bool preview=false){
 if(!preview&&!enabledOption(L"Sound"))return;
 S file=read(L"Options",L"Wav");
 if(file.empty()){MessageBeep(MB_OK);return;}
 if(!PlaySoundW(file.c_str(),nullptr,SND_FILENAME|SND_ASYNC|SND_NODEFAULT)){
 MessageBeep(MB_OK);
 if(preview)MessageBoxW(win,L"Не удалось воспроизвести файл. Выберите WAV в формате PCM.",L"ShadowOBS",MB_ICONWARNING);
 }
}
void pickSound(){
 wchar_t file[4096]{};OPENFILENAMEW o{sizeof(o)};o.hwndOwner=win;
 o.lpstrFilter=L"Звук Windows (*.wav)\0*.wav\0";o.lpstrFile=file;o.nMaxFile=4096;
 o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
 if(GetOpenFileNameW(&o)&&saveOption(L"Wav",file)){saveOption(L"Sound",L"1");notifySound(true);}
}
// Qt 6 x64: the main window exposes the same slot used by File > Settings.
bool openSettings(){
 struct Arg{V data;const char* name;};
 using Invoke=bool(*)(V,const char*,int,Arg,Arg,Arg,Arg,Arg,Arg,Arg,Arg,Arg,Arg);
 auto invoke=(Invoke)GetProcAddress(GetModuleHandleW(L"Qt6Core.dll"),"?invokeMethod@QMetaObject@@SA_NPEAVQObject@@PEBDW4ConnectionType@Qt@@VQGenericArgument@@333333333@Z");
 auto mainWindow=(V(*)())GetProcAddress(GetModuleHandleW(L"obs-frontend-api.dll"),"obs_frontend_get_main_window");
 V obj=mainWindow?mainWindow():nullptr;
 return obj&&invoke&&invoke(obj,"on_action_Settings_triggered",2,{},{},{},{},{},{},{},{},{},{});
}
void changePage(){
 advanced=!advanced;
 for(int i=1;i<=52;i++){
 HWND w=item(i);if(!w||i==40||i==18||i==6)continue;
 bool extra=i==5||i>=30;
 ShowWindow(w,advanced==extra?SW_SHOW:SW_HIDE);
 }
 label(6,advanced?L"←   Назад":L"Расширенные настройки");
 label(18,advanced?L"Настройки":L"ShadowOBS");
 InvalidateRect(win,nullptr,TRUE);
}

void paintCards(HWND h){
 PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
 FillRect(dc,&ps.rcPaint,bg);
 auto brush=SelectObject(dc,surface);auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
 int bounds[][2]={{72,270},{282,419},{431,530},{542,635}};
 if(advanced){int alt[][2]={{70,220},{224,333},{345,480},{492,636}};memcpy(bounds,alt,sizeof alt);}
 for(auto& row:bounds)RoundRect(dc,16,row[0],594,row[1],blue?10:20,blue?10:20);
 SelectObject(dc,pen);SelectObject(dc,brush);EndPaint(h,&ps);
}
