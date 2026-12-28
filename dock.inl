// Use a Qt window container for the native Windows controls. OBS owns the dock.
namespace Dock {
constexpr char id[]="ShadowOBS.Replay";
HWND host{};HFONT font{},heading{};
V dock{},mainWindow{};
using Action=void(*)(V);
Action reveal{},hide{},raise{};
using Place=void(*)(V,int,V);
using Floating=void(*)(V,bool);
Place place{};Floating floating{};
int offset=0;
bool attached=false;
HWND get(int n){return GetDlgItem(host,n);}
void text(int n,const S& value){
 wchar_t old[4096]{};GetWindowTextW(get(n),old,4096);
 if(value!=old)SetWindowTextW(get(n),value.c_str());
}
void sync(){
 if(!host||!IsWindowVisible(host))return;
 Duration::sync(host);
 for(int n:{10,11,12,13,16,17}){
 wchar_t value[4096]{};GetWindowTextW(item(n),value,4096);
 S s=value;
 if(n==16){auto p=s.find(L"          ");if(p!=S::npos)s.replace(p,10,L"\r\n");}
 if(n==10){auto sep=s.find(L"•");if(sep!=S::npos)s=L"Повтор  "+s.substr(sep);}
 text(n,s);
 }
 bool on=obs_frontend_replay_buffer_active();
 text(1,on?L"Остановить":L"Запустить");EnableWindow(get(2),on);
 text(7,enabledOption(L"AutoStart")?L"Автозапуск буфера   •   Вкл":L"Автозапуск буфера   •   Выкл");
 text(9,boot?L"Windows: вкл":L"Windows: выкл");
 text(26,minimized?L"В трей • Вкл":L"В трей • Выкл");
 text(36,Frame::caption);
 text(49,Frame::stretchAll?L"Растянуть все захваты • Вкл":L"Растянуть все захваты • Выкл");
 EnableWindow(get(36),!Frame::stretchAll);EnableWindow(get(46),!Frame::stretchAll);
 text(51,Games::smart?L"Умный выбор игры • Вкл":L"Умный выбор игры • Выкл");
 text(46,Frame::stretchAll?S(L"На весь холст"):S(L"Кадрирование   •   ")+Frame::names[Frame::mode]);
 text(47,Frame::confirm()?L"Запрос при выходе   •   Вкл":L"Запрос при выходе   •   Выкл");
 text(30,enabledOption(L"Sound")?L"Звук   •   Вкл":L"Звук   •   Выкл");
 text(32,read(L"Options",L"ByDate")==L"1"?L"По датам • Вкл":L"По датам • Выкл");
}
constexpr int height=1185;
void layout(HWND h,int pos){
 RECT r;GetClientRect(h,&r);
 SCROLLINFO si{sizeof(si),SIF_RANGE|SIF_PAGE|SIF_POS,0,height-1,(UINT)r.bottom,pos};
 offset=SetScrollInfo(h,SB_VERT,&si,TRUE);GetClientRect(h,&r);
 int w=std::max(180L,r.right-24),half=(w-8)/2;
 auto row=[&](int n,int y,int ht,int part=0){
 HWND ctl=GetDlgItem(h,n);if(!ctl)return;
 MoveWindow(ctl,12+(part==2?half+8:0),y-offset,part?half:w,ht,TRUE);
 };
 if(HWND slider=GetDlgItem(h,14))MoveWindow(slider,12,39-offset,w-110,32,TRUE);
 if(HWND apply=GetDlgItem(h,15))MoveWindow(apply,12+w-102,39-offset,102,32,TRUE);
 if(HWND title=GetDlgItem(h,10))MoveWindow(title,12,7-offset,w-83,26,TRUE);
 if(HWND undock=GetDlgItem(h,42))MoveWindow(undock,12+w-78,6-offset,78,27,TRUE);row(1,79,34,1);row(2,79,34,2);row(17,117,22);
 row(7,145,32);row(9,183,32,1);row(26,183,32,2);
 row(19,231,23);row(11,256,21);row(12,277,21);row(8,304,32);
 row(23,352,23);row(13,378,22);row(4,405,32,1);row(3,405,32,2);
 if(HWND label=GetDlgItem(h,25))MoveWindow(label,12,453-offset,w-98,23,TRUE);
 if(HWND edit=GetDlgItem(h,27))MoveWindow(edit,w-80,449-offset,92,30,TRUE);row(16,481,43);
 row(28,536,23);row(30,565,32,1);row(33,565,32,2);
 row(34,603,32,1);row(35,603,32,2);row(5,641,32,1);row(32,641,32,2);
 row(45,687,23);row(43,715,34,1);row(44,715,34,2);row(50,755,34);row(46,801,34);row(36,841,34);row(49,881,34);row(48,921,78);row(47,1001,34);row(51,1041,34);row(52,1081,34);row(41,1131,36);
 InvalidateRect(h,nullptr,TRUE);
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_HSCROLL:if((HWND)l==get(14))Duration::slide((HWND)l);return 0;
 case WM_SIZE:layout(h,offset);return 0;
 case WM_SHOWWINDOW:if(w)PostMessageW(win,WM_APP+10,0,0);break;
 case WM_MOUSEWHEEL:layout(h,offset-GET_WHEEL_DELTA_WPARAM(w)*56/120);return 0;
 case WM_VSCROLL:{
 int p=offset;RECT r;GetClientRect(h,&r);
 switch(LOWORD(w)){
 case SB_THUMBTRACK:case SB_THUMBPOSITION:p=HIWORD(w);break;
 case SB_LINEDOWN:p+=32;break;case SB_LINEUP:p-=32;break;
 case SB_PAGEUP:p-=r.bottom;break;case SB_PAGEDOWN:p+=r.bottom;break;
 default:return 0;
 }
 layout(h,p);return 0;}
 case WM_ERASEBKGND:{RECT r;GetClientRect(h,&r);FillRect((HDC)w,&r,bg);return 1;}
 case WM_CTLCOLORSTATIC:{
 int n=GetDlgCtrlID((HWND)l);HDC dc=(HDC)w;
 SetTextColor(dc,n==17||n==45||(n==10&&violet)?accent:n==10||n==19||n==23||n==25||n==28?ink:muted);
 SetBkColor(dc,dark);return (LRESULT)bg;}
 case WM_DRAWITEM:return SendMessageW(win,m,w,l);
 case WM_COMMAND:if(LOWORD(w)==42)w=41;PostMessageW(win,m,w,l);return 0;
 case WM_NCDESTROY:host=nullptr;dock=nullptr;break;
 }
 return DefWindowProcW(h,m,w,l);
}
void controls(HINSTANCE instance){
 font=CreateFontW(-15,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 heading=CreateFontW(-16,0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 auto add=[&](int n,const wchar_t* title,int type=0){
 DWORD style=type?SS_NOPREFIX|((n==16||n==48)?SS_LEFT:SS_CENTERIMAGE|SS_ENDELLIPSIS):BS_OWNERDRAW;
 HWND ctl=CreateWindowW(type?L"STATIC":L"BUTTON",title,WS_CHILD|WS_VISIBLE|style,0,0,1,1,host,(HMENU)(INT_PTR)n,instance,nullptr);
 SendMessageW(ctl,WM_SETFONT,(WPARAM)(type==2?heading:font),FALSE);
 };
 Duration::create(host,instance);add(15,L"Применить");
 add(10,L"Мгновенный повтор",2);add(42,L"В окно");add(1,L"Запустить");add(2,L"Сохранить");add(17,L"",1);
 add(7,L"Автозапуск буфера");add(9,L"Windows");add(26,L"В трей");
 add(19,L"Параметры видео",2);add(11,L"",1);add(12,L"",1);add(8,L"Настройки");
 add(23,L"Хранилище",2);add(13,L"",1);add(4,L"Открыть");add(3,L"Изменить");
 add(27,L"Изменить");add(51,L"Умный выбор игры");add(52,L"Исключения");add(25,L"Горячие клавиши",2);add(16,L"",1);
 add(28,L"Расширенные настройки",2);add(30,L"Звук");add(33,L"Выбрать WAV");
 add(34,L"Прослушать");add(35,L"Сбросить");add(5,L"Правила");add(32,L"По датам");
 add(45,L"Цветовой профиль",2);add(43,L"Стандартный");add(44,L"Для крутых");add(50,L"OBS");
 add(49,L"Растянуть все захваты");add(36,L"Источник");add(48,L"Если остались полосы, выберите источник и нажмите Ctrl+E. В поле «Тип границ» выберите «Растянуть».",1);add(46,L"Кадрирование");add(47,L"Запрос при выходе");add(41,L"В отдельное окно");layout(host,0);
}
bool create(HINSTANCE instance){
 if(host&&dock)return true;
 auto api=GetModuleHandleW(L"obs-frontend-api.dll"),widgets=GetModuleHandleW(L"Qt6Widgets.dll");
 if(!api||!widgets)return false;
 auto add=(bool(*)(const char*,const char*,V))GetProcAddress(api,"obs_frontend_add_dock_by_id");
 auto main=(V(*)())GetProcAddress(api,"obs_frontend_get_main_window");
 auto wrap=(V(*)(HWND))GetProcAddress(GetModuleHandleW(L"Qt6Gui.dll"),"?fromWinId@QWindow@@SAPEAV1@_K@Z");
 auto container=(V(*)(V,V,int))GetProcAddress(widgets,"?createWindowContainer@QWidget@@SAPEAV1@PEAVQWindow@@PEAV1@V?$QFlags@W4WindowType@Qt@@@@@Z");
 auto minSize=(void(*)(V,int,int))GetProcAddress(widgets,"?setMinimumSize@QWidget@@QEAAXHH@Z");
 auto parent=(V(*)(V))GetProcAddress(widgets,"?parentWidget@QWidget@@QEBAPEAV1@XZ");
 auto is=(bool(*)(V,const char*))GetProcAddress(GetModuleHandleW(L"Qt6Core.dll"),"?inherits@QObject@@QEBA_NPEBD@Z");
 reveal=(Action)GetProcAddress(widgets,"?show@QWidget@@QEAAXXZ");
 hide=(Action)GetProcAddress(widgets,"?hide@QWidget@@QEAAXXZ");
 raise=(Action)GetProcAddress(widgets,"?raise@QWidget@@QEAAXXZ");
 floating=(Floating)GetProcAddress(widgets,"?setFloating@QDockWidget@@QEAAX_N@Z");
 place=(Place)GetProcAddress(widgets,"?addDockWidget@QMainWindow@@QEAAXW4DockWidgetArea@Qt@@PEAVQDockWidget@@@Z");
 if(!add||!main||!wrap||!container||!minSize||!parent||!is||!reveal||!hide||!raise||!floating||!place)return false;
 mainWindow=main();if(!mainWindow||!is(mainWindow,"QMainWindow"))return false;
 WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=proc;wc.lpszClassName=L"ShadowReplayDock33";wc.hbrBackground=nullptr;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 RegisterClassW(&wc);
 host=CreateWindowW(wc.lpszClassName,L"ShadowOBS",WS_POPUP|WS_CLIPCHILDREN|WS_VSCROLL,0,0,320,500,nullptr,nullptr,instance,nullptr);
 if(!host)return false;
 V native=wrap(host),widget=native?container(native,nullptr,0):nullptr;
 if(!widget){DestroyWindow(host);return false;}
 minSize(widget,294,145);
 controls(instance);
 if(!add(id,"ShadowOBS",widget))return false;
 V ancestor=parent(widget);
 while(ancestor&&!is(ancestor,"QDockWidget"))ancestor=parent(ancestor);
 if(!ancestor)return false;
 dock=ancestor;
 blog(300,"[ShadowOBS] Dock registered");
 return true;
}
void open(bool pin){
 if(!dock||!host)return;
 if(pin){place(mainWindow,2,dock);floating(dock,false);}
 reveal(dock);raise(dock);attached=true;
 ShowWindow(win,SW_HIDE);sync();
}
void release(HINSTANCE instance){
 if(host)DestroyWindow(host);
 UnregisterClassW(L"ShadowReplayDock33",instance);
 if(font)DeleteObject(font);if(heading)DeleteObject(heading);
}
}
