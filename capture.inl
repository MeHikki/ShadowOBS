namespace Frame{extern "C" const char* obs_source_get_uuid(V);}
namespace Games {
extern "C" {
V obs_source_get_settings(V);
V obs_data_create();
const char* obs_data_get_string(V,const char*);
long long obs_data_get_int(V,const char*);
void obs_data_set_string(V,const char*,const char*);
void obs_data_set_int(V,const char*,long long);
void obs_source_update(V,V);
void obs_data_release(V);
}
std::string utf(const S& s){auto u=fs::path(s).u8string();return {(const char*)u.data(),u.size()};}
void manage(V src){
 auto uuid=Frame::obs_source_get_uuid(src);if(!uuid)return;
 S section=L"GameSource-"+fs::u8path(uuid).wstring();
 bool managed=read(section.c_str(),L"Managed")==L"1";
 if(!smart&&!managed)return;
 V settings=obs_source_get_settings(src);if(!settings)return;
 auto str=[&](const char* k){auto p=obs_data_get_string(settings,k);return p?fs::u8path(p).wstring():S{};};
 S mode=str("capture_mode"),window=str("window");long long priority=obs_data_get_int(settings,"priority");obs_data_release(settings);
 auto save=[&](auto key,const S& value){return WritePrivateProfileStringW(section.c_str(),key,value.c_str(),ini.c_str());};
 if(managed&&(mode!=L"window"||window!=read(section.c_str(),L"Assigned"))){
 WritePrivateProfileStringW(section.c_str(),nullptr,nullptr,ini.c_str());managed=false;
 }
 if(!managed&&(!smart||mode!=L"any_fullscreen"))return;
 S wanted=smart?(target.empty()?L"ShadowOBS idle:ShadowOBSIdle:__shadowobs_idle__.exe":target):read(section.c_str(),L"OldWindow");
 if(smart&&managed&&window==wanted&&priority==0)return;
 if(smart&&!managed&&(!save(L"OldWindow",window)||!save(L"Priority",std::to_wstring(priority))))return;
 if(smart&&(!save(L"Assigned",wanted)||!save(L"Managed",L"1")))return;
 V patch=obs_data_create();if(!patch)return;
 obs_data_set_string(patch,"capture_mode",smart?"window":"any_fullscreen");
 obs_data_set_string(patch,"window",utf(wanted).c_str());
 obs_data_set_int(patch,"priority",smart?0:GetPrivateProfileIntW(section.c_str(),L"Priority",0,ini.c_str()));
 obs_source_update(src,patch);obs_data_release(patch);
 if(!smart)WritePrivateProfileStringW(section.c_str(),nullptr,nullptr,ini.c_str());
}
void populate(HWND h,S entries){
 SendDlgItemMessageW(h,101,LB_RESETCONTENT,0,0);
 for(size_t p=0;p<entries.size();){
 auto end=entries.find(L'|',p);S name=entries.substr(p,end-p);
 if(!name.empty())SendDlgItemMessageW(h,101,LB_ADDSTRING,0,(LPARAM)name.c_str());
 if(end==S::npos)break;p=end+1;
 }
}
INT_PTR CALLBACK dialog(HWND h,UINT msg,WPARAM key,LPARAM){
 if(msg==WM_INITDIALOG){populate(h,excluded);return TRUE;}
 if(msg==WM_CLOSE){EndDialog(h,0);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 HWND lb=GetDlgItem(h,101);
 switch(LOWORD(key)){
 case 102:{
 wchar_t path[4096]{};OPENFILENAMEW o{sizeof(o)};o.hwndOwner=h;o.lpstrFilter=L"Приложения (*.exe)\0*.exe\0";o.lpstrFile=path;o.nMaxFile=4096;o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetOpenFileNameW(&o)){
 S name=lower(P(path).filename());if(!name.ends_with(L".exe"))return TRUE;
 auto n=SendMessageW(lb,LB_FINDSTRINGEXACT,-1,(LPARAM)name.c_str());
 if(n==LB_ERR)n=SendMessageW(lb,LB_ADDSTRING,0,(LPARAM)name.c_str());
 SendMessageW(lb,LB_SETCURSEL,n,0);
 }return TRUE;}
 case 103:{auto i=SendMessageW(lb,LB_GETCURSEL,0,0);if(i!=LB_ERR)SendMessageW(lb,LB_DELETESTRING,i,0);return TRUE;}
 case 104:populate(h,defaults);return TRUE;
 case IDOK:{
 S joined;int count=(int)SendMessageW(lb,LB_GETCOUNT,0,0);
 for(int i=0;i<count;i++){wchar_t s[4096]{};SendMessageW(lb,LB_GETTEXT,i,(LPARAM)s);if(i)joined+=L"|";joined+=s;}
 if(joined.size()>=4095){MessageBoxW(h,L"Список слишком длинный.",L"ShadowOBS",MB_ICONWARNING);return TRUE;}
 if(saveOption(L"Excluded",joined.c_str())){load();EndDialog(h,1);}return TRUE;}
 case IDCANCEL:EndDialog(h,0);return TRUE;
 }
 return FALSE;
}
}

