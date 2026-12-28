#include <vector>
namespace Games {
constexpr auto defaults=L"telegram.exe|ayugram.exe|kotatogram.exe|discord.exe|discordptb.exe|discordcanary.exe|sharex.exe|explorer.exe|applicationframehost.exe|steam.exe|steamwebhelper.exe|epicgameslauncher.exe|battle.net.exe|riotclientux.exe|eadesktop.exe|upc.exe|obs64.exe|chrome.exe|firefox.exe|msedge.exe|opera.exe|brave.exe|browser.exe|vivaldi.exe|spotify.exe|vlc.exe|whatsapp.exe|webviewhost.exe|msedgewebview2.exe|searchhost.exe|shellexperiencehost.exe|taskmgr.exe";
S excluded,target;
bool smart=true,force=true;
S lower(S s){CharLowerBuffW(s.data(),(DWORD)s.size());return s;}
void load(){
 smart=read(L"Options",L"SmartCapture",L"1")==L"1";force=true;target.clear();
 excluded=L"|"+lower(read(L"Options",L"Excluded",defaults))+L"|";
}
bool blocked(S name){return excluded.find(L"|"+lower(name)+L"|")!=S::npos;}
bool candidate(const S& dir,bool full,const S& alias){
 if(alias==L"Desktop")return false;
 if(!alias.empty()||dir.find(L"\\steamapps\\common\\")!=S::npos||dir.find(L"\\epic games\\")!=S::npos||dir.find(L"\\xboxgames\\")!=S::npos||dir.find(L"\\binaries\\win64\\")!=S::npos)return true;
 return full;
}
S escape(const S& s){
 S out;for(wchar_t c:s){if(c==L'#')out+=L"#22";else if(c==L':')out+=L"#3A";else out+=c;}return out;
}
S windowId(HWND h,const S& name){
 wchar_t title[1024]{},cls[256]{};
 if(!GetClassNameW(h,cls,256)||!IsWindowVisible(h)||IsIconic(h))return {};
 GetWindowTextW(h,title,1024);
 return escape(title)+L":"+escape(cls)+L":"+escape(name);
}
}
