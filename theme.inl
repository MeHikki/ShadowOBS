#pragma comment(lib,"msimg32")
enum class Theme {Standard,Violet,OBS};
Theme theme=Theme::Standard;
bool violet=false,blue=false;
bool themeButton(int id){return id==43||id==44||id==50;}
Theme fromButton(int id){return id==50?Theme::OBS:id==44?Theme::Violet:Theme::Standard;}
const wchar_t* themeKey(Theme t){return t==Theme::OBS?L"OBS":t==Theme::Violet?L"Violet":L"Standard";}
Theme readTheme(){
 auto name=read(L"Options",L"Theme");return name==L"OBS"?Theme::OBS:name==L"Violet"?Theme::Violet:Theme::Standard;
}
COLORREF dark,card,accent,ink,muted;
HBRUSH surface;
void applyTheme(Theme t){
 theme=t;blue=t==Theme::OBS;violet=t==Theme::Violet;
 dark=violet?RGB(16,14,24):RGB(28,29,30);
 card=violet?RGB(29,25,42):RGB(39,41,43);
 accent=violet?RGB(195,166,255):RGB(83,218,148);
 ink=violet?RGB(248,245,255):RGB(239,240,240);
 muted=violet?RGB(193,183,212):RGB(177,181,185);
 if(blue){
 dark=RGB(29,31,38);card=RGB(39,42,51);accent=RGB(113,140,220);
 ink=RGB(255,255,255);muted=RGB(192,198,213);
 }
 if(bg)DeleteObject(bg);if(surface)DeleteObject(surface);
 bg=CreateSolidBrush(dark);surface=CreateSolidBrush(card);
}
void buttonFace(DRAWITEMSTRUCT* d,bool active,bool onDock){
 HDC dc=d->hDC;int saved=SaveDC(dc);
 int id=d->CtlID,w=d->rcItem.right,h=d->rcItem.bottom;
 bool choice=themeButton(id),selected=choice&&theme==fromButton(id);
 bool disabled=d->itemState&ODS_DISABLED,down=d->itemState&ODS_SELECTED;
 COLORREF swatch=id==50?RGB(113,140,220):id==44?RGB(188,151,255):RGB(83,218,148);
 COLORREF base=blue?RGB(60,64,77):violet?RGB(47,40,65):RGB(59,63,66);
 if(choice&&selected)base=blue?RGB(33,62,151):violet?RGB(65,46,99):RGB(27,76,56);
 else if(down)base=blue?RGB(26,50,120):violet?RGB(83,54,143):RGB(50,108,80);
 else if(active&&!disabled)base=blue?RGB(40,76,184):violet?RGB(105,62,203):RGB(23,122,77);
 FillRect(dc,&d->rcItem,onDock||id==40||id==6||id==2?bg:surface);
 SelectObject(dc,GetStockObject(DC_BRUSH));SetDCBrushColor(dc,base);
 SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,selected?swatch:blue&&active&&!disabled?RGB(71,107,215):violet?RGB(66,56,89):base);
 RoundRect(dc,0,0,w,h,blue?8:14,blue?8:14);
 if(violet&&active&&!down&&!disabled){
 HRGN clip=CreateRoundRectRgn(0,0,w+1,h+1,14,14);
 ExtSelectClipRgn(dc,clip,RGN_AND);DeleteObject(clip);
 TRIVERTEX v[]={{0,0,0x6000,0x3600,0xc500,0},{w,h,0x8c00,0x4200,0xd200,0}};
 GRADIENT_RECT rect{0,1};GradientFill(dc,v,2,&rect,1,GRADIENT_FILL_RECT_H);
 }
 if(choice){
 int x=onDock?12:15,y=h/2;
 SelectObject(dc,GetStockObject(NULL_PEN));SetDCBrushColor(dc,swatch);
 Ellipse(dc,x-5,y-5,x+6,y+6);
 }
 RestoreDC(dc,saved);
}
