namespace Keys {
extern "C" {
 void obs_enum_hotkeys(EnumCB,V);
 int obs_key_from_name(const char*);
 V obs_data_create_from_json(const char*);
 V obs_data_get_array(V,const char*);
 void obs_data_array_release(V);
 void obs_hotkey_load(size_t,V);
 void config_set_string(V,const char*,const char*,const char*);
}
constexpr const char* names[]={"OBSBasic.StartReplayBuffer","OBSBasic.StopReplayBuffer","OBSBasic.SaveReplayBuffer"};
struct Choice{std::string json;Combination combo{};};
struct Edit{Choice keys[2];size_t ids[3]={SIZE_MAX,SIZE_MAX,SIZE_MAX};bool conflict=false;};
int index(V hot){
 const char* n=hot?obs_hotkey_get_name(hot):nullptr;
 if(n)for(int j=0;j<3;j++)if(!strcmp(n,names[j]))return j;return -1;
}
bool lookup(V ctx,size_t id,V hot){int i=index(hot);if(i>=0)((Edit*)ctx)->ids[i]=id;return true;}
bool equal(Combination a,Combination b){return a.key&&a.key==b.key&&a.modifiers==b.modifiers;}
bool conflict(V ctx,size_t,V bind){
 auto& edit=*(Edit*)ctx;int j=index(obs_hotkey_binding_get_hotkey(bind));
 for(int i=0;i<2;i++){
 if(j>=0&&!edit.keys[j/2].json.empty())continue;
 if(equal(edit.keys[i].combo,obs_hotkey_binding_get_key_combination(bind)))edit.conflict=true;
 }
 return true;
}
Choice choice(HWND h,int id){
 int n=(int)SendDlgItemMessageW(h,id,CB_GETCURSEL,0,0);if(n<=0)return {};
 if(n==1)return {"{\"bindings\":[]}"};
 wchar_t text[64]{};SendDlgItemMessageW(h,id,CB_GETLBTEXT,n,(LPARAM)text);
 auto key="OBS_KEY_"+Games::utf(text);
 Choice c;c.combo.key=obs_key_from_name(key.c_str());
 c.json="{\"bindings\":[{\"key\":\""+key+"\"";
 const char* flags[]={"control","alt","shift"};unsigned bits[]={4,8,2};
 for(int j=0;j<3;j++)if(IsDlgButtonChecked(h,id+j+1)==BST_CHECKED){
 c.combo.modifiers|=bits[j];c.json+=",\""+std::string(flags[j])+"\":true";
 }
 c.json+="}]}";return c;
}
S apply(Edit& e){
 if(equal(e.keys[0].combo,e.keys[1].combo))return L"Выберите разные сочетания для управления и сохранения.";
 obs_enum_hotkeys(lookup,&e);obs_enum_hotkey_bindings(conflict,&e);
 if(e.conflict)return L"Сочетание уже занято другим действием OBS.";
 V config=obs_frontend_get_profile_config();if(!config)return L"Нет активного профиля.";
 std::string previous[3];
 for(int j=0;j<3;j++){
 if(e.keys[j/2].json.empty())continue;
 if(e.ids[j]==SIZE_MAX)return L"OBS ещё не зарегистрировала действие. Включите буфер и попробуйте снова.";
 const char* p=config_get_string(config,"Hotkeys",names[j]);previous[j]=p?p:"";
 }
 for(int j=0;j<3;j++)if(!e.keys[j/2].json.empty())config_set_string(config,"Hotkeys",names[j],e.keys[j/2].json.c_str());
 if(config_save_safe(config,"tmp",nullptr)!=0){
 for(int j=0;j<3;j++)if(!e.keys[j/2].json.empty())config_set_string(config,"Hotkeys",names[j],previous[j].c_str());
 return L"Не удалось сохранить профиль OBS.";
 }
 for(int j=0;j<3;j++){
 if(e.keys[j/2].json.empty())continue;
 V data=obs_data_create_from_json(e.keys[j/2].json.c_str());
 V array=obs_data_get_array(data,"bindings");
 obs_hotkey_load(e.ids[j],array);obs_data_array_release(array);Games::obs_data_release(data);
 }
 return {};
}
INT_PTR CALLBACK dialog(HWND h,UINT msg,WPARAM key,LPARAM){
 if(msg==WM_INITDIALOG){
 for(int id:{110,120}){
 auto add=[&](S s){SendDlgItemMessageW(h,id,CB_ADDSTRING,0,(LPARAM)s.c_str());};
 add(L"Не менять");add(L"Снять");
 for(int n=1;n<=24;n++)add(L"F"+std::to_wstring(n));
 for(auto c:S(L"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"))add(S(1,c));
 for(auto k:{L"SPACE",L"HOME",L"END",L"INSERT",L"DELETE",L"UP",L"DOWN",L"LEFT",L"RIGHT"})add(k);
 SendDlgItemMessageW(h,id,CB_SETCURSEL,0,0);
 }return TRUE;
 }
 if(msg==WM_CLOSE){EndDialog(h,0);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 if(LOWORD(key)==IDCANCEL){EndDialog(h,0);return TRUE;}
 if(LOWORD(key)==IDOK){
 Edit e;e.keys[0]=choice(h,110);e.keys[1]=choice(h,120);
 if(e.keys[0].json.empty()&&e.keys[1].json.empty()){EndDialog(h,0);return TRUE;}
 S err=apply(e);if(err.empty())EndDialog(h,1);else MessageBoxW(h,err.c_str(),L"ShadowOBS",MB_ICONWARNING);
 return TRUE;
 }return FALSE;
}
}
