HWND win;HFONT normal,bold,large;HBRUSH bg;
#include "theme.inl"
HWND item(int id){return GetDlgItem(win,id);}
void label(int id,S s){
 wchar_t old[4096]{};GetWindowTextW(item(id),old,4096);if(old[0]&&s==old)return;
 SetWindowTextW(item(id),s.c_str());InvalidateRect(item(id),nullptr,TRUE);
}
S cfg(V c,const char* sec,const char* key){
 auto p=config_get_string(c,sec,key);return p?fs::u8path(p).wstring():S{};
}
#include <commctrl.h>
#include "options.inl"
#include "integration.inl"
#include "capture.inl"
#include "bindings.inl"
#include "framing.inl"
#include "duration.inl"
void refresh(){
 label(7,enabledOption(L"AutoStart")?L"Автозапуск   •   Вкл":L"Автозапуск   •   Выкл");
 if(advanced){
 label(51,Games::smart?L"Умный выбор игры • Вкл":L"Умный выбор игры • Выкл");
 label(36,Frame::caption);
 label(49,Frame::stretchAll?L"Растянуть все захваты • Вкл":L"Растянуть все захваты • Выкл");
 EnableWindow(item(36),!Frame::stretchAll);EnableWindow(item(46),!Frame::stretchAll);
 label(46,Frame::stretchAll?S(L"На весь холст"):S(L"Кадрирование • ")+Frame::names[Frame::mode]);
 label(47,Frame::confirm()?L"Запрос при выходе • Вкл":L"Запрос при выходе • Выкл");
 label(30,enabledOption(L"Sound")?L"Звук   •   Вкл":L"Звук   •   Выкл");
 label(31,read(L"Options",L"Wav",L"Системный звук Windows"));
 label(32,read(L"Options",L"ByDate")==L"1"?L"По датам   •   Вкл":L"По датам   •   Выкл");
 return;
 }
 bool on=obs_frontend_replay_buffer_active();
 label(1,on?L"ВКЛ   •   Остановить":L"ВЫКЛ   •   Запустить");
 EnableWindow(item(2),on);
 V c=obs_frontend_get_profile_config();
 if(c){
 bool adv=cfg(c,"Output","Mode")==L"Advanced";auto sec=adv?"AdvOut":"SimpleOutput";
 auto num=[&](auto section,auto key){return std::to_wstring(config_get_int(c,section,key));};
 Duration::load(c,sec);Duration::sync(win);
 label(10,L"Мгновенный повтор   •   "+Duration::format(Duration::draft));
 label(11,num("Video","OutputCX")+L" × "+num("Video","OutputCY")+L"   /   "+cfg(c,"Video","FPSCommon")+L" FPS");
 label(12,cfg(c,sec,"RecEncoder")+L"   •   "+cfg(c,sec,"RecFormat2"));
 }
 label(13,root.wstring());

 label(16,shortcuts());
 boot=startsWindows();minimized=tray();
 label(9,boot?L"Запуск с Windows включён":L"Запуск с Windows выключен");
 label(26,minimized?L"Запускать OBS в трее   •   Вкл":L"Запускать OBS в трее   •   Выкл");
 std::lock_guard lock(mu);label(17,status);
}
void browse(){
 IFileOpenDialog* d=nullptr;
 if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&d))))return;
 DWORD flags=0;d->GetOptions(&flags);d->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);
 IShellItem* sel=nullptr;
 if(SUCCEEDED(d->Show(win))&&SUCCEEDED(d->GetResult(&sel))){
 PWSTR path=nullptr;
 if(SUCCEEDED(sel->GetDisplayName(SIGDN_FILESYSPATH,&path))){
 if(WritePrivateProfileStringW(L"Options",L"Folder",path,ini.c_str()))root=path;
 else MessageBoxW(win,L"Не удалось сохранить настройки",L"ShadowOBS",MB_ICONERROR);
 CoTaskMemFree(path);
 }sel->Release();
 }d->Release();
}
#include "dock.inl"
HINSTANCE instance;
void detachDock(){
 if(Dock::dock)Dock::hide(Dock::dock);
 Dock::attached=false;saveOption(L"Docked",L"0");
 refresh();ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);
}
LRESULT CALLBACK panel(HWND h,UINT msg,WPARAM key,LPARAM data){
 switch(msg){
 case WM_APP+10:
 if(Dock::host&&IsWindowVisible(Dock::host)&&!Dock::attached){
 if(advanced)changePage();
 Dock::attached=true;saveOption(L"Docked",L"1");ShowWindow(win,SW_HIDE);
 }
 refresh();Dock::sync();return 0;
 case WM_CLOSE:ShowWindow(h,SW_HIDE);return 0;
 case WM_PAINT:paintCards(h);return 0;
 case WM_APP+3:notifySound();return 0;
 case WM_HSCROLL:if((HWND)data==item(14))Duration::slide((HWND)data);return 0;
 case WM_TIMER:{

 if(key==3){if(selectRecording()||--attempts<=0)KillTimer(h,3);return 0;}

 if(key==2){
 KillTimer(h,2);
 if(autoPending&&!obs_frontend_replay_buffer_active()){
 obs_frontend_replay_buffer_start();
 blog(300,"[ShadowOBS] Requested replay buffer autostart");
 }
 autoPending=false;return 0;
 }
 Duration::tick();foreground();check();Frame::tick();
 static int n;if((IsWindowVisible(h)||(Dock::host&&IsWindowVisible(Dock::host)))&&++n%4==0){refresh();Dock::sync();}
 return 0;}

 case WM_COMMAND:
 switch(LOWORD(key)){
 case 27:DialogBoxW(instance,MAKEINTRESOURCEW(302),GetAncestor((HWND)data,GA_ROOT),Keys::dialog);break;
 case 51:if(saveOption(L"SmartCapture",Games::smart?L"0":L"1")){Games::load();foreground();Frame::tick();}break;
 case 52:DialogBoxW(instance,MAKEINTRESOURCEW(301),GetAncestor((HWND)data,GA_ROOT),Games::dialog);break;
 case 40:
 if(Dock::create(instance)){
 if(advanced)changePage();
 Dock::open(true);saveOption(L"Docked",L"1");
 }else MessageBoxW(h,L"Не удалось подключить панель OBS.",L"ShadowOBS",MB_ICONWARNING);
 break;
 case 41:detachDock();break;
 case 49:Frame::tick();if(Frame::toggleAll())Frame::tick();else MessageBoxW(h,L"Не удалось сохранить выбор для текущей сцены.",L"ShadowOBS",MB_ICONWARNING);break;
 case 36:Frame::cycle();Frame::tick();break;
 case 46:{
 int next=(Frame::mode+1)%5;
 if(saveOption(L"Framing",std::to_wstring(next).c_str())){Frame::mode=next;Frame::tick();}
 break;}
 case 47:if(!Frame::setConfirm(!Frame::confirm()))MessageBoxW(h,L"Не удалось сохранить настройку выхода OBS.",L"ShadowOBS",MB_ICONWARNING);break;
 case 43:case 44:case 50:{
 Theme next=fromButton(LOWORD(key));
 if(saveOption(L"Theme",themeKey(next))){
 applyTheme(next);
 for(HWND target:{win,Dock::host})if(target)RedrawWindow(target,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
 }
 break;}
 case 15:Duration::commit(GetParent((HWND)data));break;
 case 1:autoPending=false;if(obs_frontend_replay_buffer_active())obs_frontend_replay_buffer_stop();else obs_frontend_replay_buffer_start();break;
 case 2:if(obs_frontend_replay_buffer_active())obs_frontend_replay_buffer_save();break;
 case 3:browse();break;
 case 6:changePage();break;
 case 7:autoPending=false;saveOption(L"AutoStart",enabledOption(L"AutoStart")?L"0":L"1");break;
 case 9:if(!toggleWindows())MessageBoxW(h,L"Не удалось изменить ярлык автозагрузки.",L"ShadowOBS",MB_ICONWARNING);break;
 case 26:if(!toggleTray())MessageBoxW(h,L"Не удалось сохранить параметры трея.",L"ShadowOBS",MB_ICONWARNING);break;
 case 8:if(openSettings()){attempts=50;SetTimer(h,3,100,nullptr);ShowWindow(h,SW_HIDE);}else MessageBoxW(h,L"Откройте Файл → Настройки в OBS.",L"ShadowOBS",MB_OK);break;
 case 30:saveOption(L"Sound",enabledOption(L"Sound")?L"0":L"1");break;
 case 32:saveOption(L"ByDate",read(L"Options",L"ByDate")==L"1"?L"0":L"1");break;
 case 33:pickSound();break;
 case 34:notifySound(true);break;
 case 35:saveOption(L"Wav",nullptr);break;
 case 4:ShellExecuteW(h,L"open",root.c_str(),nullptr,nullptr,SW_SHOW);break;
 case 5:ShellExecuteW(h,L"open",L"notepad.exe",(L"\""+ini.wstring()+L"\"").c_str(),nullptr,SW_SHOW);break;
 }refresh();Dock::sync();return 0;
 case WM_CTLCOLORSTATIC:{
 HDC dc=(HDC)key;int id=GetDlgCtrlID((HWND)data);
 SetTextColor(dc,(id==17||id==18&&violet||id==39)?accent:(id==48||id==20||id==21||id==24||id==31||id==13)?muted:ink);bool top=id==18||id==17;SetBkColor(dc,top?dark:card);return (LRESULT)(top?bg:surface);}
 case WM_DRAWITEM:{
 auto d=(DRAWITEMSTRUCT*)data;auto dc=d->hDC;
 bool active=(d->CtlID==51&&Games::smart)||(d->CtlID==15&&Duration::pending())||(d->CtlID==49&&Frame::stretchAll)||(d->CtlID==46&&!Frame::stretchAll&&Frame::mode!=Frame::Off)||(d->CtlID==47&&Frame::confirm())||(d->CtlID==9&&boot)||(d->CtlID==26&&minimized)||(d->CtlID==7&&enabledOption(L"AutoStart"))||(d->CtlID==30&&enabledOption(L"Sound"))||(d->CtlID==32&&read(L"Options",L"ByDate")==L"1")||d->CtlID==2||(d->CtlID==1&&obs_frontend_replay_buffer_active());
 bool embedded=GetParent(d->hwndItem)==Dock::host;
 buttonFace(d,active,embedded);
 if(d->CtlID==9&&d->hwndItem==item(9)){
 auto tile=CreateSolidBrush(RGB(245,248,250));
 for(int i=0;i<2;i++)for(int j=0;j<2;j++){RECT r{14+12*i,10+12*j,24+12*i,20+12*j};FillRect(dc,&r,tile);}DeleteObject(tile);return TRUE;
 }
 wchar_t s[128];GetWindowTextW(d->hwndItem,s,128);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,d->itemState&ODS_DISABLED?muted:RGB(255,255,255));
 RECT title=d->rcItem;if(themeButton(d->CtlID))title.left+=embedded?18:22;
 DrawTextW(dc,s,-1,&title,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);return TRUE;}
 }
 return DefWindowProcW(h,msg,key,data);
}
void show(V){
 refresh();
 if(Dock::attached&&Dock::dock){Dock::open(false);return;}
 ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);
}
API bool obs_module_load(){
 GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&panel,&instance);
 wchar_t path[MAX_PATH];
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,path)))return false;
 ini=P(path)/L"ShadowOBS"/L"settings.ini";

 std::error_code ec;fs::create_directories(ini.parent_path(),ec);
 if(!fs::exists(ini,ec)){
 auto f=_wfopen(ini.c_str(),L"wx, ccs=UTF-16LE");
 if(!f)return false;
 fputws(L"[Options]\n; ByDate=1 добавляет папку с датой. Перезапустите OBS после правки Folder.\nByDate=0\n\n[Games]\n; Имя процесса=Папка. Для исключения укажите Desktop.\ncs2.exe=Counter-Strike 2\ndota2.exe=Dota 2\nVALORANT-Win64-Shipping.exe=VALORANT\nGTA5.exe=Grand Theft Auto V\n",f);fclose(f);
 }
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_MYVIDEO,nullptr,0,path)))return false;
 root=read(L"Options",L"Folder",(P(path)/L"ShadowOBS").c_str());fs::create_directories(root,ec);
 applyTheme(readTheme());WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=panel;wc.lpszClassName=L"ShadowOBS33";wc.hbrBackground=nullptr;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 if(!RegisterClassW(&wc))return false;
 DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT rc{0,0,610,700};AdjustWindowRect(&rc,style,FALSE);
 win=CreateWindowW(wc.lpszClassName,L"ShadowOBS",style,CW_USEDEFAULT,CW_USEDEFAULT,rc.right-rc.left,rc.bottom-rc.top,nullptr,nullptr,instance,nullptr);
 if(!win)return false;
 BOOL yes=TRUE;DwmSetWindowAttribute(win,20,&yes,sizeof yes);
 auto font=[](int size,int weight){return CreateFontW(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");};
 normal=font(18,400);bold=font(20,600);large=font(32,700);
 auto add=[](int id,int x,int y,int w,const wchar_t* s=L"",HFONT f=nullptr){
 bool btn=id==27||id==51||id==52||id==15||id==49||id==36||id==46||id==47||themeButton(id)||id==40||id<10||id==26||id==30||id==32||(id>=33&&id<=35);
 HWND ctl=CreateWindowW(btn?L"BUTTON":L"STATIC",s,(((id>=30&&id!=40)||id==5)?0:WS_VISIBLE)|WS_CHILD|(btn?BS_OWNERDRAW:SS_ENDELLIPSIS|SS_NOPREFIX|SS_CENTERIMAGE),x,y,w,42,win,(HMENU)(INT_PTR)id,instance,nullptr);
 SendMessageW(ctl,WM_SETFONT,(WPARAM)(f?f:normal),TRUE);
 };
 add(18,26,15,202,L"ShadowOBS",large);add(40,232,15,136,L"Встроить");add(2,380,15,204,L"Сохранить повтор");
 add(10,34,82,338,L"",bold);add(1,378,82,198);
 Duration::create(win,instance);add(15,378,126,198,L"Применить");
 add(24,34,168,332,L"Запускать буфер вместе с OBS");add(7,378,168,198);
 add(9,34,216,50);add(26,96,216,480);
 add(19,34,293,323,L"Параметры видео",bold);add(8,364,293,212,L"Открыть настройки");
 add(20,34,335,150,L"Разрешение");add(11,196,335,378);
 add(21,34,371,150,L"Кодировщик");add(12,196,371,378);
 add(23,34,441,218,L"Хранилище",bold);add(4,264,441,174,L"Открыть папку");add(3,448,441,128,L"Изменить");
 add(13,34,483,540);
 add(25,34,546,314,L"Горячие клавиши",bold);add(27,376,545,200,L"Изменить");add(16,34,585,540);
 add(17,21,646,304);add(6,333,646,258,L"Расширенные настройки");
 add(36,34,78,540,L"Источник • Авто");
 add(46,30,126,244);add(47,282,126,298);
 add(49,30,174,300);add(48,341,174,240,L"Вручную: Ctrl+E → Растянуть");
 add(31,34,229,330);add(30,378,229,198);
 add(33,34,278,185,L"Поменять звук");add(34,229,278,168,L"Прослушать");add(35,407,278,169,L"Сбросить");
 add(38,34,360,540,L"Сортировка повторов",bold);
 add(5,34,419,296,L"Правила сортировки");add(32,342,419,234);
 add(39,34,495,540,L"Цветовой профиль",bold);
 add(43,34,537,177,L"Стандартный");add(44,220,537,177,L"Для крутых");add(50,406,537,170,L"OBS");
 add(51,34,587,300);add(52,346,587,228,L"Исключения");
 HWND hint=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,0,0,0,0,win,nullptr,instance,nullptr);
 if(hint){
 TOOLINFOW t{sizeof(t)};t.uFlags=TTF_IDISHWND|TTF_SUBCLASS;t.hwnd=win;t.uId=(UINT_PTR)item(9);
 t.lpszText=const_cast<wchar_t*>(L"Запускать OBS при входе в Windows");
 SendMessageW(hint,TTM_ADDTOOLW,0,(LPARAM)&t);
 }
 obs_frontend_add_tools_menu_item("ShadowOBS",show,nullptr);
 if(read(L"Options",L"Docked")==L"1")Dock::attached=Dock::create(instance);
 return true;
}
API void obs_module_post_load(){
 
 
 Games::load();Frame::init();last=replay();worker=std::thread(run);SetTimer(win,1,250,nullptr);autoPending=enabledOption(L"AutoStart");if(autoPending)SetTimer(win,2,3500,nullptr);
}
API void obs_module_unload(){
 KillTimer(win,2);KillTimer(win,1);KillTimer(win,3);
 {std::lock_guard lock(mu);done=true;}cv.notify_one();if(worker.joinable())worker.join();
 Dock::release(instance);DestroyWindow(win);UnregisterClassW(L"ShadowOBS33",instance);
 for(auto f:{normal,bold,large})DeleteObject(f);DeleteObject(bg);DeleteObject(surface);
}
