struct Combination{unsigned modifiers;int key;};
struct Dstr{char* array;size_t len,capacity;};
using EnumCB=bool(*)(V,size_t,V);
extern "C" {
void obs_enum_hotkey_bindings(EnumCB,V);
V obs_hotkey_binding_get_hotkey(V);
const char* obs_hotkey_get_name(V);
Combination obs_hotkey_binding_get_key_combination(V);
void obs_key_combination_to_str(Combination,Dstr*);
V obs_frontend_get_user_config();
bool config_get_bool(V,const char*,const char*);
void config_set_bool(V,const char*,const char*,bool);
int config_save_safe(V,const char*,const char*);
}
struct Bindings{S start,stop,save;};
bool collect(V data,size_t,V binding){
 auto& b=*static_cast<Bindings*>(data);
 auto k=obs_hotkey_binding_get_hotkey(binding);if(!k)return true;
 auto name=obs_hotkey_get_name(k);if(!name)return true;
 S* dst=!strcmp(name,"OBSBasic.StartReplayBuffer")?&b.start:
 !strcmp(name,"OBSBasic.StopReplayBuffer")?&b.stop:
 !strcmp(name,"OBSBasic.SaveReplayBuffer")?&b.save:nullptr;
 if(dst){
 Dstr s{};obs_key_combination_to_str(obs_hotkey_binding_get_key_combination(binding),&s);
 if(s.array&&s.len){if(!dst->empty())*dst+=L" / ";*dst+=fs::u8path(s.array).wstring();}
 bfree(s.array);
 }
 return true;
}
S shortcuts(){
 Bindings b;obs_enum_hotkey_bindings(collect,&b);
 for(auto s:{&b.start,&b.stop,&b.save})if(s->empty())*s=L"—";
 return (b.start==b.stop?L"Вкл / выкл    "+b.start:L"Вкл   "+b.start+L"     Выкл   "+b.stop)+L"          Сохранить    "+b.save;
}
P startupLink(){
 wchar_t dir[MAX_PATH]{};
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_STARTUP,nullptr,0,dir)))return {};
 return P(dir)/L"ShadowOBS - OBS Studio Standard.lnk";
}
bool startsWindows(){
 auto link=startupLink();return !link.empty()&&GetFileAttributesW(link.c_str())!=INVALID_FILE_ATTRIBUTES;
}
bool toggleWindows(){
 auto link=startupLink();if(link.empty())return false;
 if(startsWindows())return DeleteFileW(link.c_str())!=FALSE;
 wchar_t exe[4096];if(!GetModuleFileNameW(nullptr,exe,4096))return false;
 IShellLinkW* shell=nullptr;IPersistFile* file=nullptr;
 if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&shell))))return false;
 bool ok=SUCCEEDED(shell->SetPath(exe))&&SUCCEEDED(shell->SetWorkingDirectory(P(exe).parent_path().c_str()))&&
 SUCCEEDED(shell->SetArguments(L""))&&SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&file)))&&SUCCEEDED(file->Save(link.c_str(),TRUE));
 if(file)file->Release();shell->Release();return ok;
}
bool tray(){
 V cfg=obs_frontend_get_user_config();
 return cfg&&config_get_bool(cfg,"BasicWindow","SysTrayEnabled")&&config_get_bool(cfg,"BasicWindow","SysTrayWhenStarted");
}
bool toggleTray(){
 V cfg=obs_frontend_get_user_config();if(!cfg)return false;
 bool oldEnabled=config_get_bool(cfg,"BasicWindow","SysTrayEnabled");
 bool oldStart=config_get_bool(cfg,"BasicWindow","SysTrayWhenStarted");
 bool next=!tray();
 if(next)config_set_bool(cfg,"BasicWindow","SysTrayEnabled",true);
 config_set_bool(cfg,"BasicWindow","SysTrayWhenStarted",next);
 if(config_save_safe(cfg,"tmp",nullptr)==0)return true;
 config_set_bool(cfg,"BasicWindow","SysTrayEnabled",oldEnabled);
 config_set_bool(cfg,"BasicWindow","SysTrayWhenStarted",oldStart);return false;
}
// OBS 33 ships Qt 6 x64. Resolve the settings widgets by object name, independent of locale.
bool selectRecording(){
 auto widgets=GetModuleHandleW(L"Qt6Widgets.dll");auto core=GetModuleHandleW(L"Qt6Core.dll");
 if(!widgets||!core)return false;
 struct StringView{V storage;const wchar_t* text;ptrdiff_t len;};
 auto find=(V(*)(V,const StringView&,V,int))GetProcAddress(core,"?qt_qFindChild_helper@@YAPEAVQObject@@PEBV1@AEBVQString@@AEBUQMetaObject@@V?$QFlags@W4FindChildOption@Qt@@@@@Z");
 auto active=(V(*)())GetProcAddress(widgets,"?activeModalWidget@QApplication@@SAPEAVQWidget@@XZ");
 V dlg=active?active():nullptr;if(!dlg||!find)return false;
 auto child=[&](const wchar_t* s,const char* cls){
 V type=(V)GetProcAddress(widgets,("?staticMetaObject@"+std::string(cls)+"@@2UQMetaObject@@B").c_str());
 return type?find(dlg,{nullptr,s,(ptrdiff_t)wcslen(s)},type,1):nullptr;
 };
 auto list=child(L"listWidget","QListWidget"),pages=child(L"settingsPages","QStackedWidget"),out=child(L"outputPage","QWidget");
 auto tabs=child(L"advOutTabs","QTabWidget"),rec=child(L"advOutputRecordTab","QWidget");
 using Index=int(*)(V,V);using Set=void(*)(V,int);using Get=int(*)(V);
 auto page=(Index)GetProcAddress(widgets,"?indexOf@QStackedWidget@@QEBAHPEBVQWidget@@@Z");
 auto tab=(Index)GetProcAddress(widgets,"?indexOf@QTabWidget@@QEBAHPEBVQWidget@@@Z");
 auto row=(Set)GetProcAddress(widgets,"?setCurrentRow@QListWidget@@QEAAXH@Z");
 auto set=(Set)GetProcAddress(widgets,"?setCurrentIndex@QTabWidget@@QEAAXH@Z");
 auto current=(Get)GetProcAddress(widgets,"?currentIndex@QTabWidget@@QEBAHXZ");
 auto selected=(Get)GetProcAddress(widgets,"?currentRow@QListWidget@@QEBAHXZ");
 if(!list||!pages||!out||!tabs||!rec||!page||!tab||!row||!set||!current||!selected)return false;
 int i=page(pages,out),j=tab(tabs,rec);if(i<0||j<0)return false;
 row(list,i);set(tabs,j);
 if(selected(list)!=i||current(tabs)!=j)return false;
 blog(300,"[ShadowOBS] Output / Recording selected (%d, %d)",i,j);return true;
}
int attempts=0;bool boot=false,minimized=false;

