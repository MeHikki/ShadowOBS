#include "ShadowOBS.cpp"
#include <cassert>
#include <fstream>
std::string modeTest="any_fullscreen",windowTest="prev";
long long priorityTest=2;
extern "C" {
V obs_source_get_settings(V v){return v;}
V obs_data_create(){return (V)1;}
const char* obs_data_get_string(V,const char* k){return !strcmp(k,"window")?windowTest.c_str():modeTest.c_str();}
long long obs_data_get_int(V,const char*){return priorityTest;}
void obs_data_set_string(V,const char* k,const char* s){(!strcmp(k,"window")?windowTest:modeTest)=s;}
void obs_data_set_int(V,const char*,long long i){priorityTest=i;}
void obs_source_update(V,V){}
void obs_data_release(V){}
void obs_enum_hotkeys(EnumCB cb,V p){for(size_t i=1;i<=3;i++)cb(p,i,(V)i);}
int obs_key_from_name(const char*){return 6;}
V obs_data_create_from_json(const char*){return (V)1;}
V obs_data_get_array(V,const char*){return (V)1;}
void obs_data_array_release(V){}
void obs_hotkey_load(size_t,V){}
void config_set_string(V,const char*,const char*,const char*){}
void obs_enum_hotkey_bindings(EnumCB cb,V p){for(size_t i=1;i<=3;i++)cb(p,i,(V)i);}
V obs_hotkey_binding_get_hotkey(V k){return k;}
const char* obs_hotkey_get_name(V k){return k==(V)1?"OBSBasic.StartReplayBuffer":k==(V)2?"OBSBasic.StopReplayBuffer":"OBSBasic.SaveReplayBuffer";}
Combination obs_hotkey_binding_get_key_combination(V k){return {0,k==(V)3?6:8};}
void obs_key_combination_to_str(Combination k,Dstr* s){s->array=_strdup(k.key==6?"F6":"F8");s->len=2;}
bool trayState=false,prompt=true;
V obs_frontend_get_user_config(){return win;}
bool config_get_bool(V,const char*,const char* key){if(!strcmp(key,"ConfirmOnExit"))return prompt;return !strcmp(key,"SysTrayEnabled")||trayState;}
void config_set_bool(V,const char*,const char* key,bool v){if(!strcmp(key,"ConfirmOnExit"))prompt=v;if(!strcmp(key,"SysTrayWhenStarted"))trayState=v;}
int config_save_safe(V,const char*,const char*){return 0;}
void obs_frontend_add_tools_menu_item(const char*,void(*)(V),V){}
std::string clip;
char* obs_frontend_get_last_replay(){return _strdup(clip.c_str());}
void bfree(V p){free(p);}
bool enabled=false;
bool obs_frontend_replay_buffer_active(){return enabled;}
void obs_frontend_replay_buffer_start(){enabled=true;}
void obs_frontend_replay_buffer_stop(){enabled=false;}
void obs_frontend_replay_buffer_save(){}
V obs_frontend_get_profile_config(){return win;}
long long seconds=35;
void config_set_int(V,const char*,const char*,long long t){seconds=t;}
long long config_get_int(V,const char*,const char*){return seconds;}
const char* config_get_string(V,const char*,const char*){return "Advanced";}
void blog(int,const char*,...){}
}
namespace Frame{
State sample{};unsigned width=1280,height=960;
extern "C" {
V obs_frontend_get_current_scene(){return win;}V obs_scene_from_source(V s){return s;}void obs_source_release(V){}
void obs_scene_enum_items(V s,Callback cb,V d){cb(s,s,d);}
V obs_sceneitem_get_source(V i){return i;}
const char* sourceType="game_capture";
const char* obs_source_get_id(V){return sourceType;}
const char* obs_source_get_name(V){return "Test";}
const char* obs_source_get_uuid(V){return "test";}
unsigned obs_source_get_width(V){return width;}unsigned obs_source_get_height(V){return height;}
long long obs_sceneitem_get_id(V){return 1;}bool obs_sceneitem_visible(V){return true;}
void obs_sceneitem_defer_update_begin(V){}void obs_sceneitem_defer_update_end(V){}
#define VALUE(fn,t,field) t obs_sceneitem_get_##fn(V){return sample.field;} void obs_sceneitem_set_##fn(V,t v){sample.field=v;}
VALUE(alignment,unsigned,align)
VALUE(bounds_alignment,unsigned,anchor)
VALUE(bounds_type,int,type)
VALUE(bounds_crop,bool,clip)
VALUE(rot,float,rotation)
#define VEC(fn,t) void obs_sceneitem_get_##fn(V,t* v){*v=sample.fn;}void obs_sceneitem_set_##fn(V,const t* v){sample.fn=*v;}
VEC(pos,Vec)
VEC(scale,Vec)
VEC(bounds,Vec)
VEC(crop,Crop)
}
void verify(){
 assert(!prompt);SendMessageW(win,WM_COMMAND,47,0);assert(prompt);init();assert(prompt);
 Context c{L"Demo",{2560,1440}};sample.scale={1.333f,1.2f};sample.pos={8,12};
 visit(win,win,&c);assert(sample.type==1&&sample.bounds.x==2560&&sample.bounds.y==1440);
 width=2560;height=1440;visit(win,win,&c);assert(sample.type==1);
 width=3440;visit(win,win,&c);assert(sample.type==3&&sample.clip);
 width=0;visit(win,win,&c);assert(sample.type==0&&sample.scale.y==1.2f&&sample.pos.x==8);
 width=1440;height=1080;mode=Fit;visit(win,win,&c);assert(sample.type==2);
 mode=Off;visit(win,win,&c);assert(sample.type==0&&sample.scale.x==1.333f);mode=Auto;
 sourceType="monitor_capture";list.clear();inspect(win,win,nullptr);list.push_back({L"cs",L"CS2",2,0,0,true,true,false});
 choose(c);assert(c.chosen==1);visit(win,win,&c);assert(sample.type==1);
 list[1].w=1280;list[1].h=960;choose(c);assert(c.chosen==2);visit(win,win,&c);assert(sample.type==0);
 selection=L"test";choose(c);assert(c.chosen==1);selection.clear();
 list[1].w=0;list[0].w=2560;list[0].h=1440;choose(c);assert(c.chosen==0);
 bindScene(L"Demo");assert(toggleAll());mode=Off;
 choose(c);assert(c.chosen==-1);
 for(auto id:{"game_capture","monitor_capture","window_capture"}){
 sourceType=id;visit(win,win,&c);assert(sample.type==1&&sample.bounds.x==2560);
 width=0;visit(win,win,&c);assert(sample.type==0&&sample.pos.x==8);width=3440;
 }
 sourceType="dshow_input";visit(win,win,&c);assert(sample.type==0);
 bindScene(L"Other");assert(!stretchAll);bindScene(L"Demo");assert(stretchAll);
 sourceType="game_capture";visit(win,win,&c);assert(sample.type==1);
 assert(toggleAll());visit(win,win,&c);assert(sample.type==0&&sample.scale.y==1.2f);mode=Auto;
}
}
int main(){
 P tmp=fs::current_path()/std::to_wstring(GetTickCount64());fs::create_directory(tmp);
 assert(obs_module_load());
 ini=tmp/L"test.ini";
 Games::load();assert(Games::blocked(L"Telegram.EXE")&&!Games::blocked(L"mytelegram.exe"));
 assert(Games::candidate(L"game",true,L"")&&!Games::candidate(L"game",false,L""));
 Games::target=L"game:cls:game.exe";Games::manage((V)1);assert(modeTest=="window"&&windowTest=="game:cls:game.exe");
 Games::target.clear();Games::manage((V)1);assert(windowTest.find("__shadowobs_idle__")!=std::string::npos);
 Games::smart=false;Games::manage((V)1);assert(modeTest=="any_fullscreen"&&windowTest=="prev"&&priorityTest==2);
 Keys::Edit e;e.keys[0]={"test",{0,6}};assert(!Keys::apply(e).empty()&&e.conflict);
 for(int i:{301,302})assert(FindResourceW(nullptr,MAKEINTRESOURCEW(i),RT_DIALOG));
 assert(clean(L"..")==L"Desktop"&&clean(L"CON")==L"_CON");
 root=tmp;obs_module_post_load();Frame::verify();refresh();assert(Duration::draft==35);SendMessageW(item(14),TBM_SETPOS,TRUE,60);Duration::slide(item(14));assert(seconds==35&&Duration::pending());assert(Duration::store()&&seconds==300);assert(Duration::format(300)==L"5:00");
 WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=Dock::proc;cls.lpszClassName=L"TestDock";RegisterClassW(&cls);
 Dock::host=CreateWindowW(cls.lpszClassName,L"Test",WS_POPUP|WS_VSCROLL,0,0,294,720,nullptr,nullptr,instance,nullptr);
 Dock::controls(instance);Duration::sync(Dock::host);
 for(HWND slider:{item(14),Dock::get(14)}){
 assert(SendMessageW(slider,TBM_GETLINESIZE,0,0)==1&&SendMessageW(slider,TBM_GETPAGESIZE,0,0)==1);
 for(int n=1;n<=120;n++){SendMessageW(slider,TBM_SETPOS,TRUE,n);Duration::slide(slider);assert(Duration::draft==n*5);}
 }
 for(int t:{5,10,35,40,595,600}){
 SendMessageW(Dock::get(14),TBM_SETPOS,TRUE,t/5);
 SendMessageW(Dock::host,WM_HSCROLL,0,(LPARAM)Dock::get(14));
 assert(Duration::draft==t&&Duration::pending());SendMessageW(win,WM_COMMAND,15,(LPARAM)Dock::get(15));
 assert(seconds==t&&SendMessageW(item(14),TBM_GETPOS,0,0)==t/5);
 }
 SendMessageW(win,WM_TIMER,2,0);assert(enabled);enabled=false;SendMessageW(win,WM_COMMAND,6,0);assert(advanced);SendMessageW(win,WM_COMMAND,50,0);assert(blue&&readTheme()==Theme::OBS&&accent==RGB(113,140,220));applyTheme(readTheme());assert(blue);SendMessageW(win,WM_COMMAND,44,0);assert(violet&&!blue&&read(L"Options",L"Theme")==L"Violet");SendMessageW(win,WM_COMMAND,43,0);assert(!violet&&!blue&&read(L"Options",L"Theme")==L"Standard");SendMessageW(win,WM_COMMAND,30,0);assert(!enabledOption(L"Sound"));SendMessageW(win,WM_COMMAND,6,0);assert(!advanced);assert(shortcuts().find(L"F8")!=S::npos&&shortcuts().find(L"F6")!=S::npos);assert(toggleTray()&&tray());SendMessageW(win,WM_COMMAND,1,0);assert(enabled);
 category=L"Игра";clip="test-replay-"+std::to_string(GetTickCount64())+".mkv";
 std::ofstream(clip)<<"demo";check();check();obs_module_unload();
 auto dir=tmp/category;
 assert(std::distance(fs::directory_iterator(dir),fs::directory_iterator{})==1);
 Job j{clip,dir,category,L"test"};
 for(int i=0;i<2;i++){std::ofstream(clip)<<i;assert(!transfer(j));}
 assert(fs::exists(dir/L"Игра test (1).mkv"));fs::remove_all(tmp);
 puts("PASS");
}
