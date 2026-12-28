// The OBS scene item owns its transform. Keep the original across OBS restarts.
#include <vector>
namespace Frame {
struct Vec {float x,y;};
struct Crop {int left,top,right,bottom;};
struct State {
 Vec pos,scale,bounds;
 float rotation;
 unsigned align,anchor;
 int type;
 bool clip; unsigned char reserved[3];
 Crop crop;
};
using Callback=bool(*)(V,V,V);
extern "C" {
 V obs_frontend_get_current_scene();
 V obs_scene_from_source(V);
 void obs_source_release(V);
 void obs_scene_enum_items(V,Callback,V);
 V obs_sceneitem_get_source(V);
 const char* obs_source_get_id(V);
 const char* obs_source_get_name(V);
 const char* obs_source_get_uuid(V);
 unsigned obs_source_get_width(V);
 unsigned obs_source_get_height(V);
 long long obs_sceneitem_get_id(V);
 bool obs_sceneitem_visible(V);
 void obs_sceneitem_defer_update_begin(V);
 void obs_sceneitem_defer_update_end(V);
#define FIELD(name,T) T obs_sceneitem_get_##name(V); void obs_sceneitem_set_##name(V,T);
 FIELD(alignment,unsigned)
 FIELD(bounds_alignment,unsigned)
 FIELD(bounds_type,int)
 FIELD(bounds_crop,bool)
 FIELD(rot,float)
#undef FIELD
#define VECTOR(name,T) void obs_sceneitem_get_##name(V,T*); void obs_sceneitem_set_##name(V,const T*);
 VECTOR(pos,Vec)
 VECTOR(scale,Vec)
 VECTOR(bounds,Vec)
 VECTOR(crop,Crop)
#undef VECTOR
}
enum Mode {Auto,Stretch,Cover,Fit,Off};
int mode=Auto;
const wchar_t* names[]={L"Авто",L"Растянуть",L"Покрытие",L"Подогнать",L"Выкл"};
void load(){
 mode=GetPrivateProfileIntW(L"Options",L"Framing",Auto,ini.c_str());
 if(mode<Auto||mode>Off)mode=Auto;
}
bool confirm(){
 V c=obs_frontend_get_user_config();return !c||config_get_bool(c,"General","ConfirmOnExit");
}
bool setConfirm(bool value){
 V c=obs_frontend_get_user_config();if(!c)return false;
 bool was=confirm();if(was==value)return true;
 config_set_bool(c,"General","ConfirmOnExit",value);
 if(config_save_safe(c,"tmp",nullptr)==0)return true;
 config_set_bool(c,"General","ConfirmOnExit",was);return false;
}
void init(){
 load();
 if(read(L"Options",L"ExitPromptInitialized")!=L"1"&&setConfirm(false))
 WritePrivateProfileStringW(L"Options",L"ExitPromptInitialized",L"1",ini.c_str());
}
State current(V i){
 State s{};
 obs_sceneitem_get_pos(i,&s.pos);obs_sceneitem_get_scale(i,&s.scale);
 obs_sceneitem_get_bounds(i,&s.bounds);obs_sceneitem_get_crop(i,&s.crop);
 s.rotation=obs_sceneitem_get_rot(i);s.align=obs_sceneitem_get_alignment(i);
 s.anchor=obs_sceneitem_get_bounds_alignment(i);s.type=obs_sceneitem_get_bounds_type(i);
 s.clip=obs_sceneitem_get_bounds_crop(i);return s;
}
void apply(V i,const State& s){
 obs_sceneitem_defer_update_begin(i);
 obs_sceneitem_set_alignment(i,s.align);obs_sceneitem_set_bounds_alignment(i,s.anchor);
 obs_sceneitem_set_rot(i,s.rotation);obs_sceneitem_set_crop(i,&s.crop);
 obs_sceneitem_set_bounds_type(i,s.type);obs_sceneitem_set_bounds(i,&s.bounds);
 obs_sceneitem_set_bounds_crop(i,s.clip);obs_sceneitem_set_scale(i,&s.scale);
 obs_sceneitem_set_pos(i,&s.pos);obs_sceneitem_defer_update_end(i);
}
struct Context{S scene;Vec canvas;long long chosen=-1;};
struct Candidate{S uuid,name;long long item;unsigned w,h;bool visible,game,screen;};
std::vector<Candidate> list;
S sceneKey,selection,caption=L"Источник • Авто";
bool inspect(V,V i,V){
 V src=obs_sceneitem_get_source(i);if(!src)return true;
 auto id=obs_source_get_id(src),uuid=obs_source_get_uuid(src),name=obs_source_get_name(src);
 if(!id||!uuid||!name)return true;
 bool game=!strcmp(id,"game_capture"),screen=!strcmp(id,"monitor_capture");
 if(game)Games::manage(src);
 if(!game&&!screen&&strcmp(id,"window_capture"))return true;
 list.push_back({fs::u8path(uuid).wstring(),fs::u8path(name).wstring(),obs_sceneitem_get_id(i),
 obs_source_get_width(src),obs_source_get_height(src),obs_sceneitem_visible(i),game,screen});
 return true;
}
bool stretchAll=false;
void bindScene(const S& key){
 if(sceneKey==key)return;
 sceneKey=key;selection=read(L"FrameSource",key.c_str());
 stretchAll=read(L"StretchVisible",key.c_str())==L"1";
}
bool toggleAll(){
 if(sceneKey.empty()||!WritePrivateProfileStringW(L"StretchVisible",sceneKey.c_str(),stretchAll?L"0":L"1",ini.c_str()))return false;
 stretchAll=!stretchAll;return true;
}
void choose(Context& c){
 if(stretchAll){
 c.chosen=-1;
 int count=0;for(auto& a:list)if(a.visible&&a.w&&a.h)++count;
 caption=L"Активных захватов: "+std::to_wstring(count);return;
 }
 c.chosen=0;const Candidate* pick=nullptr;
 int rank=0;
 for(auto& a:list){
 bool live=a.visible&&a.w&&a.h;
 int score=!selection.empty()?(a.uuid==selection?3:0):!live?0:a.game?2:a.screen?1:0;
 if(score>rank){rank=score;pick=&a;}
 }
 caption=selection.empty()?L"Авто • ":L"Источник • ";
 if(!pick){caption+=selection.empty()?L"Нет кадра":L"Не найден";return;}
 caption+=pick->name;
 if(!pick->visible||!pick->w||!pick->h){caption+=L" • Нет кадра";return;}
 caption+=L" • "+std::to_wstring(pick->w)+L"×"+std::to_wstring(pick->h);
 if(selection.empty()&&pick->screen&&pick->w==c.canvas.x&&pick->h==c.canvas.y)return;
 c.chosen=pick->item;
}
void cycle(){
 if(sceneKey.empty())return;
 S next;
 if(selection.empty()&&!list.empty())next=list.front().uuid;
 else for(size_t n=1;n<list.size();n++)if(list[n-1].uuid==selection){next=list[n].uuid;break;}
 if(WritePrivateProfileStringW(L"FrameSource",sceneKey.c_str(),next.c_str(),ini.c_str()))selection=next;
}
State target(Vec canvas,unsigned w,unsigned h){
 State s{};s.bounds=canvas;s.align=5;s.scale={1,1};
 // OBS_BOUNDS_STRETCH, SCALE_INNER, SCALE_OUTER. Center any excess.
 if(stretchAll){s.type=1;return s;}
 s.type=mode==Fit?2:mode==Cover?3:1;
 if(mode==Auto&&double(w)*canvas.y>double(h)*canvas.x*1.01)s.type=3;
 s.clip=s.type==3;return s;
}
bool visit(V,V i,V data){
 V src=obs_sceneitem_get_source(i);if(!src)return true;
 const char* id=obs_source_get_id(src);
 if(!id||(strcmp(id,"game_capture")&&strcmp(id,"monitor_capture")&&strcmp(id,"window_capture")))return true;
 auto& c=*(Context*)data;
 auto uuid=obs_source_get_uuid(src);if(!uuid)return true;
 S key=c.scene+L"_"+std::to_wstring(obs_sceneitem_get_id(i))+L"_"+fs::u8path(uuid).wstring();
 unsigned w=obs_source_get_width(src),h=obs_source_get_height(src);
 State orig{};
 if((c.chosen!=-1&&c.chosen!=obs_sceneitem_get_id(i))||(!stretchAll&&mode==Off)||!w||!h||!obs_sceneitem_visible(i)){
 if(GetPrivateProfileStructW(L"Original",key.c_str(),&orig,sizeof(orig),ini.c_str())){
 apply(i,orig);
 WritePrivateProfileStringW(L"Original",key.c_str(),nullptr,ini.c_str());
 }
 return true;
 }
 State now=current(i),next=target(c.canvas,w,h);
 if(now.pos.x==0&&now.pos.y==0&&now.bounds.x==next.bounds.x&&now.bounds.y==next.bounds.y&&
 now.align==next.align&&now.anchor==0&&now.rotation==0&&now.type==next.type&&now.clip==next.clip&&
 now.scale.x>0&&now.scale.y>0&&!memcmp(&now.crop,&next.crop,sizeof(Crop)))return true;
 if(!GetPrivateProfileStructW(L"Original",key.c_str(),&orig,sizeof(orig),ini.c_str())&&
 !WritePrivateProfileStructW(L"Original",key.c_str(),&now,sizeof(now),ini.c_str()))return true;
 apply(i,next);blog(300,"[ShadowOBS] %s %ux%u -> %.0fx%.0f bounds=%d",id,w,h,c.canvas.x,c.canvas.y,next.type);return true;
}
void tick(){
 V profile=obs_frontend_get_profile_config();if(!profile)return;
 float w=(float)config_get_int(profile,"Video","BaseCX"),h=(float)config_get_int(profile,"Video","BaseCY");
 if(w<=0||h<=0)return;
 V source=obs_frontend_get_current_scene();if(!source)return;
 V scene=obs_scene_from_source(source);auto uuid=obs_source_get_uuid(source);
 if(scene&&uuid){Context ctx{fs::u8path(uuid).wstring(),{w,h}};
 bindScene(ctx.scene);
 list.clear();obs_scene_enum_items(scene,inspect,nullptr);choose(ctx);obs_scene_enum_items(scene,visit,&ctx);}
 obs_source_release(source);
}
}
