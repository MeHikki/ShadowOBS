#pragma comment(lib,"comctl32")
extern "C" void config_set_int(V,const char*,const char*,long long);
namespace Duration {
constexpr int step=5;
int saved=0,draft=0,limit=600;
bool restarting=false;
ULONGLONG deadline=0;
V owner=nullptr;
std::string section;
S format(int t){
 wchar_t b[32];swprintf_s(b,L"%d:%02d",t/60,t%60);return b;
}
bool pending(){return draft!=saved&&!restarting;}
void load(V c,const char* sec){
 int value=(int)config_get_int(c,sec,"RecRBTime");
 if(c!=owner||section!=sec||value!=saved){
 owner=c;section=sec;saved=draft=value;limit=std::max(600,value);
 }
}
LRESULT CALLBACK paint(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){
 PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
 FillRect(dc,&r,GetParent(h)==win?surface:bg);
 RECT track{},thumb{};SendMessageW(h,TBM_GETCHANNELRECT,0,(LPARAM)&track);SendMessageW(h,TBM_GETTHUMBRECT,0,(LPARAM)&thumb);
 int x=(thumb.left+thumb.right)/2,y=r.bottom/2;
 auto old=SelectObject(dc,GetStockObject(DC_BRUSH));auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
 SetDCBrushColor(dc,blue?RGB(78,85,102):violet?RGB(73,62,97):RGB(75,81,84));
 RoundRect(dc,track.left,y-3,track.right,y+3,6,6);
 SetDCBrushColor(dc,accent);RoundRect(dc,track.left,y-3,x+1,y+3,6,6);
 Ellipse(dc,x-7,y-7,x+8,y+8);
 if(GetFocus()==h){SetDCBrushColor(dc,dark);Ellipse(dc,x-3,y-3,x+4,y+4);}
 SelectObject(dc,old);SelectObject(dc,pen);EndPaint(h,&ps);return 0;
 }
 if(m==WM_NCDESTROY)RemoveWindowSubclass(h,paint,1);
 return DefSubclassProc(h,m,w,l);
}
void create(HWND parent,HINSTANCE instance){
 INITCOMMONCONTROLSEX init{sizeof(init),ICC_BAR_CLASSES};InitCommonControlsEx(&init);
 HWND h=CreateWindowW(TRACKBAR_CLASSW,L"Длительность повтора в секундах",WS_CHILD|WS_VISIBLE|WS_TABSTOP|TBS_NOTICKS|TBS_HORZ,
 34,126,332,32,parent,(HMENU)14,instance,nullptr);
 SetWindowSubclass(h,paint,1,0);SendMessageW(h,TBM_SETRANGEMIN,FALSE,1);
 SendMessageW(h,TBM_SETLINESIZE,0,1);SendMessageW(h,TBM_SETPAGESIZE,0,1);
}
void sync(HWND parent){
 HWND h=GetDlgItem(parent,14);if(!h)return;
 if(SendMessageW(h,TBM_GETRANGEMAX,0,0)!=limit/step)SendMessageW(h,TBM_SETRANGEMAX,TRUE,limit/step);
 int pos=std::clamp((draft+step/2)/step,1,limit/step);
 if(SendMessageW(h,TBM_GETPOS,0,0)!=pos)SendMessageW(h,TBM_SETPOS,TRUE,pos);
 EnableWindow(GetDlgItem(parent,15),pending());EnableWindow(h,!restarting);
}
void slide(HWND h){
 draft=step*(int)SendMessageW(h,TBM_GETPOS,0,0);
 InvalidateRect(h,nullptr,FALSE);
 HWND parent=GetParent(h);
 S title=S(parent==win?L"Мгновенный повтор   •   ":L"Повтор  •  ")+format(draft);
 SetWindowTextW(GetDlgItem(parent,10),title.c_str());
 EnableWindow(GetDlgItem(parent,15),pending());
}
bool valid(){
 auto c=obs_frontend_get_profile_config();
 return c&&owner==c&&section==(cfg(c,"Output","Mode")==L"Advanced"?"AdvOut":"SimpleOutput")&&config_get_int(c,section.c_str(),"RecRBTime")==saved;
}
bool store(){
 if(!valid()||draft<step||draft%step||draft>limit)return false;
 config_set_int(owner,section.c_str(),"RecRBTime",draft);
 if(config_save_safe(owner,"tmp",nullptr)!=0){config_set_int(owner,section.c_str(),"RecRBTime",saved);return false;}
 saved=draft;return true;
}
void commit(HWND parent){
 if(!pending())return;
 bool active=obs_frontend_replay_buffer_active();
 int choice=IDNO;
 if(active){
 S msg=L"Новая длительность: "+format(draft)+L". Перезапустить буфер сейчас?\n\nДа — несохранённый фрагмент будет потерян.\nНет — новое время вступит в силу при следующем запуске буфера.\nОтмена — оставить прежнее время.";
 choice=MessageBoxW(parent,msg.c_str(),L"ShadowOBS",MB_YESNOCANCEL|MB_DEFBUTTON2|MB_ICONQUESTION);
 if(choice==IDCANCEL){draft=saved;return;}
 }
 if(!store()){MessageBoxW(parent,L"Не удалось сохранить время. Проверьте активный профиль OBS.",L"ShadowOBS",MB_ICONWARNING);return;}
 if(choice==IDYES&&obs_frontend_replay_buffer_active()){
 restarting=true;deadline=GetTickCount64()+15000;obs_frontend_replay_buffer_stop();
 }else if(active){std::lock_guard lock(mu);status=L"Новое время — со старта буфера";}
}
void tick(){
 if(!restarting)return;
 if(!obs_frontend_replay_buffer_active()){
 restarting=false;if(valid())obs_frontend_replay_buffer_start();
 }else if(GetTickCount64()>deadline){restarting=false;std::lock_guard lock(mu);status=L"Перезапустите буфер вручную";}
}
}
