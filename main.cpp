#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <cmath>
#include <string>

enum { ID_STYLE=100, ID_EFFECT, ID_R, ID_G, ID_B, ID_BRIGHT, ID_ALPHA, ID_SIZE, ID_GAP, ID_WIDTH, ID_EFFECTSIZE, ID_TOGGLE, ID_HIDE, ID_EXIT };
struct Config { int style=0,effect=0,r=0,g=220,b=255,bright=100,alpha=95,size=16,gap=5,width=2,effectSize=34; } cfg;
HWND overlayWnd=nullptr, controlWnd=nullptr, toggleBtn=nullptr; HHOOK mouseHook=nullptr; DWORD shotTick=0; NOTIFYICONDATAW nid{}; bool sightVisible=true;
HBRUSH panelBrush=nullptr, fieldBrush=nullptr;
const wchar_t* iniName=L"NOIR-SIGHT.ini";

int clampi(int v,int a,int b){return v<a?a:v>b?b:v;}
COLORREF sightColor(){ double f=cfg.bright/100.0; return RGB(clampi((int)(cfg.r*f),0,255),clampi((int)(cfg.g*f),0,255),clampi((int)(cfg.b*f),0,255)); }
std::wstring iniPath(){ wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr,p,MAX_PATH); std::wstring s=p; auto n=s.find_last_of(L"\\/"); return s.substr(0,n+1)+iniName; }
void loadCfg(){auto p=iniPath(); cfg.style=GetPrivateProfileIntW(L"Sight",L"Style",0,p.c_str());cfg.effect=GetPrivateProfileIntW(L"Sight",L"Effect",0,p.c_str());cfg.r=GetPrivateProfileIntW(L"Sight",L"R",0,p.c_str());cfg.g=GetPrivateProfileIntW(L"Sight",L"G",220,p.c_str());cfg.b=GetPrivateProfileIntW(L"Sight",L"B",255,p.c_str());cfg.bright=GetPrivateProfileIntW(L"Sight",L"Brightness",100,p.c_str());cfg.alpha=GetPrivateProfileIntW(L"Sight",L"Opacity",95,p.c_str());cfg.size=GetPrivateProfileIntW(L"Sight",L"Size",16,p.c_str());cfg.gap=GetPrivateProfileIntW(L"Sight",L"Gap",5,p.c_str());cfg.width=GetPrivateProfileIntW(L"Sight",L"Width",2,p.c_str());cfg.effectSize=GetPrivateProfileIntW(L"Sight",L"EffectSize",34,p.c_str());}
void saveOne(const wchar_t*k,int v){auto p=iniPath();wchar_t b[20];wsprintfW(b,L"%d",v);WritePrivateProfileStringW(L"Sight",k,b,p.c_str());}
void saveCfg(){saveOne(L"Style",cfg.style);saveOne(L"Effect",cfg.effect);saveOne(L"R",cfg.r);saveOne(L"G",cfg.g);saveOne(L"B",cfg.b);saveOne(L"Brightness",cfg.bright);saveOne(L"Opacity",cfg.alpha);saveOne(L"Size",cfg.size);saveOne(L"Gap",cfg.gap);saveOne(L"Width",cfg.width);saveOne(L"EffectSize",cfg.effectSize);}

void drawSight(HDC dc){
  int vx=GetSystemMetrics(SM_XVIRTUALSCREEN),vy=GetSystemMetrics(SM_YVIRTUALSCREEN);
  RECT pr{}; GetWindowRect(GetDesktopWindow(),&pr); int cx=GetSystemMetrics(SM_CXSCREEN)/2-vx,cy=GetSystemMetrics(SM_CYSCREEN)/2-vy;
  COLORREF c=sightColor(); HPEN pen=CreatePen(PS_SOLID,cfg.width,c); HGDIOBJ old=SelectObject(dc,pen); HBRUSH brush=CreateSolidBrush(c); HGDIOBJ oldB=SelectObject(dc,brush);
  int s=cfg.size,g=cfg.gap;
  if(cfg.style==0||cfg.style==1){MoveToEx(dc,cx-g-s,cy,nullptr);LineTo(dc,cx-g,cy);MoveToEx(dc,cx+g,cy,nullptr);LineTo(dc,cx+g+s,cy);MoveToEx(dc,cx,cy-g-s,nullptr);LineTo(dc,cx,cy-g);MoveToEx(dc,cx,cy+g,nullptr);LineTo(dc,cx,cy+g+s);}
  if(cfg.style==0||cfg.style==2){int d=max(3,cfg.width+2);Ellipse(dc,cx-d/2,cy-d/2,cx+(d+1)/2,cy+(d+1)/2);}
  if(cfg.style==3){SelectObject(dc,GetStockObject(NULL_BRUSH));Ellipse(dc,cx-s,cy-s,cx+s,cy+s);}
  if(cfg.style==4){MoveToEx(dc,cx-s,cy+g,nullptr);LineTo(dc,cx,cy-g);LineTo(dc,cx+s,cy+g);}
  DWORD elapsed=GetTickCount()-shotTick;
  if(shotTick&&elapsed<280&&cfg.effect<3){double p=elapsed/280.0;int r=s+g+(int)(p*cfg.effectSize);HPEN ep=CreatePen(PS_SOLID,max(1,cfg.width),c);SelectObject(dc,ep);SelectObject(dc,GetStockObject(NULL_BRUSH));
    if(cfg.effect==0)Ellipse(dc,cx-r,cy-r,cx+r,cy+r);
    else if(cfg.effect==1){for(int i=0;i<8;i++){double a=i*3.14159265/4;int r2=s+g+cfg.effectSize*(1-p);MoveToEx(dc,cx+(int)(cos(a)*(s+g)),cy+(int)(sin(a)*(s+g)),nullptr);LineTo(dc,cx+(int)(cos(a)*r2),cy+(int)(sin(a)*r2));}}
    else {int q=(int)(cfg.effectSize*(1-p));MoveToEx(dc,cx-q,cy-q,nullptr);LineTo(dc,cx+q,cy+q);MoveToEx(dc,cx+q,cy-q,nullptr);LineTo(dc,cx-q,cy+q);} DeleteObject(ep);
  }
  SelectObject(dc,old);SelectObject(dc,oldB);DeleteObject(pen);DeleteObject(brush);
}

LRESULT CALLBACK OverlayProc(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT rc{};GetClientRect(h,&rc);FillRect(dc,&rc,(HBRUSH)GetStockObject(BLACK_BRUSH));drawSight(dc);EndPaint(h,&ps);return 0;}if(m==WM_ERASEBKGND)return 1;if(m==WM_TIMER){InvalidateRect(h,nullptr,FALSE);return 0;}return DefWindowProcW(h,m,w,l);}
LRESULT CALLBACK MouseProc(int n,WPARAM w,LPARAM l){if(n>=0&&w==WM_LBUTTONDOWN){shotTick=GetTickCount();InvalidateRect(overlayWnd,nullptr,TRUE);}return CallNextHookEx(mouseHook,n,w,l);}
void label(HWND p,const wchar_t*t,int x,int y,int w=120){CreateWindowW(L"STATIC",t,WS_CHILD|WS_VISIBLE,x,y,w,24,p,nullptr,nullptr,nullptr);}
HWND slider(HWND p,int id,int y,int lo,int hi,int val){HWND h=CreateWindowExW(0,TRACKBAR_CLASSW,L"",WS_CHILD|WS_VISIBLE|TBS_NOTICKS,155,y,225,28,p,(HMENU)(INT_PTR)id,nullptr,nullptr);SendMessageW(h,TBM_SETRANGE,TRUE,MAKELONG(lo,hi));SendMessageW(h,TBM_SETPOS,TRUE,val);return h;}
HWND combo(HWND p,int id,int y,const wchar_t**items,int count,int sel){HWND h=CreateWindowW(WC_COMBOBOXW,L"",WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST,155,y,225,200,p,(HMENU)(INT_PTR)id,nullptr,nullptr);for(int i=0;i<count;i++)SendMessageW(h,CB_ADDSTRING,0,(LPARAM)items[i]);SendMessageW(h,CB_SETCURSEL,sel,0);return h;}
void syncTrack(int id,int pos){switch(id){case ID_R:cfg.r=pos;break;case ID_G:cfg.g=pos;break;case ID_B:cfg.b=pos;break;case ID_BRIGHT:cfg.bright=pos;break;case ID_ALPHA:cfg.alpha=pos;SetLayeredWindowAttributes(overlayWnd,RGB(0,0,0),(BYTE)(255*cfg.alpha/100),LWA_COLORKEY);break;case ID_SIZE:cfg.size=pos;break;case ID_GAP:cfg.gap=pos;break;case ID_WIDTH:cfg.width=pos;break;case ID_EFFECTSIZE:cfg.effectSize=pos;break;}InvalidateRect(overlayWnd,nullptr,TRUE);saveCfg();}
void updateToggle(){sightVisible=!sightVisible;ShowWindow(overlayWnd,sightVisible?SW_SHOWNOACTIVATE:SW_HIDE);if(toggleBtn)SetWindowTextW(toggleBtn,sightVisible?L"\u95dc\u9589\u6e96\u5fc3  F8":L"\u958b\u555f\u6e96\u5fc3  F8");}
void addTray(HWND h){nid.cbSize=sizeof(nid);nid.hWnd=h;nid.uID=1;nid.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;nid.uCallbackMessage=WM_APP+1;nid.hIcon=LoadIconW(nullptr,IDI_APPLICATION);lstrcpyW(nid.szTip,L"NOIR SIGHT - \u96d9\u64ca\u958b\u555f\u8a2d\u5b9a");Shell_NotifyIconW(NIM_ADD,&nid);}
LRESULT CALLBACK ControlProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CREATE){panelBrush=CreateSolidBrush(RGB(18,21,25));fieldBrush=CreateSolidBrush(RGB(29,34,40));HFONT font=CreateFontW(-17,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft JhengHei UI");const wchar_t*styles[]={L"\u6df7\u5408\u6e96\u5fc3",L"\u5341\u5b57\u6e96\u5fc3",L"\u4e2d\u5fc3\u5713\u9ede",L"\u5713\u74b0\u6e96\u5fc3",L"\u5012 V \u6e96\u5fc3"};const wchar_t*effects[]={L"\u64f4\u6563\u8108\u885d",L"\u653e\u5c04\u5149\u8292",L"\u4ea4\u53c9\u9583\u5149",L"\u95dc\u9589\u7279\u6548"};
  CreateWindowW(L"STATIC",L"NOIR SIGHT",WS_CHILD|WS_VISIBLE,28,22,300,38,h,nullptr,nullptr,nullptr);label(h,L"\u6e96\u5fc3\u6a23\u5f0f",30,82);combo(h,ID_STYLE,78,styles,5,cfg.style);label(h,L"\u5c04\u64ca\u7279\u6548",30,120);combo(h,ID_EFFECT,116,effects,4,cfg.effect);
  struct S{int id,y,lo,hi,v;const wchar_t*t;} ss[]={{ID_R,158,0,255,cfg.r,L"\u7d05\u8272 R"},{ID_G,196,0,255,cfg.g,L"\u7da0\u8272 G"},{ID_B,234,0,255,cfg.b,L"\u85cd\u8272 B"},{ID_BRIGHT,272,10,150,cfg.bright,L"\u4eae\u5ea6"},{ID_ALPHA,310,10,100,cfg.alpha,L"\u900f\u660e\u5ea6"},{ID_SIZE,348,2,60,cfg.size,L"\u6e96\u5fc3\u5c3a\u5bf8"},{ID_GAP,386,0,30,cfg.gap,L"\u4e2d\u5fc3\u9593\u8ddd"},{ID_WIDTH,424,1,10,cfg.width,L"\u7dda\u689d\u5bec\u5ea6"},{ID_EFFECTSIZE,462,8,100,cfg.effectSize,L"\u7279\u6548\u5e45\u5ea6"}};for(auto&s:ss){label(h,s.t,30,s.y+3);slider(h,s.id,s.y,s.lo,s.hi,s.v);}CreateWindowW(L"STATIC",L"\u25cf \u6e96\u5fc3\u904b\u884c\u4e2d  |  F8 \u5feb\u901f\u5207\u63db",WS_CHILD|WS_VISIBLE,30,510,340,28,h,nullptr,nullptr,nullptr);toggleBtn=CreateWindowW(L"BUTTON",L"\u95dc\u9589\u6e96\u5fc3  F8",WS_CHILD|WS_VISIBLE,24,550,116,38,h,(HMENU)ID_TOGGLE,nullptr,nullptr);CreateWindowW(L"BUTTON",L"\u96b1\u85cf\u8a2d\u5b9a",WS_CHILD|WS_VISIBLE,150,550,116,38,h,(HMENU)ID_HIDE,nullptr,nullptr);CreateWindowW(L"BUTTON",L"\u7d50\u675f\u7a0b\u5f0f",WS_CHILD|WS_VISIBLE,276,550,116,38,h,(HMENU)ID_EXIT,nullptr,nullptr);for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))SendMessageW(c,WM_SETFONT,(WPARAM)font,TRUE);RegisterHotKey(h,1,0,VK_F8);addTray(h);return 0;}
 if(m==WM_CTLCOLORSTATIC){HDC dc=(HDC)w;SetTextColor(dc,RGB(218,222,227));SetBkMode(dc,TRANSPARENT);return (LRESULT)panelBrush;}
 if(m==WM_CTLCOLORBTN){HDC dc=(HDC)w;SetTextColor(dc,RGB(218,222,227));SetBkColor(dc,RGB(29,34,40));return (LRESULT)fieldBrush;}
 if(m==WM_CTLCOLOREDIT||m==WM_CTLCOLORLISTBOX){HDC dc=(HDC)w;SetTextColor(dc,RGB(235,237,240));SetBkColor(dc,RGB(29,34,40));return (LRESULT)fieldBrush;}
 if(m==WM_HSCROLL){HWND c=(HWND)l;syncTrack(GetDlgCtrlID(c),(int)SendMessageW(c,TBM_GETPOS,0,0));return 0;}
 if(m==WM_COMMAND){int id=LOWORD(w);if(HIWORD(w)==CBN_SELCHANGE){int v=(int)SendMessageW((HWND)l,CB_GETCURSEL,0,0);if(id==ID_STYLE)cfg.style=v;else if(id==ID_EFFECT)cfg.effect=v;saveCfg();InvalidateRect(overlayWnd,nullptr,TRUE);}if(id==ID_TOGGLE)updateToggle();if(id==ID_HIDE)ShowWindow(h,SW_HIDE);if(id==ID_EXIT)DestroyWindow(h);return 0;}
 if(m==WM_HOTKEY&&w==1){updateToggle();return 0;}
 if(m==WM_APP+1){if(l==WM_LBUTTONDBLCLK){ShowWindow(h,SW_SHOW);SetForegroundWindow(h);}if(l==WM_RBUTTONUP){POINT p;GetCursorPos(&p);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"\u958b\u555f\u8a2d\u5b9a");AppendMenuW(menu,MF_STRING,2,L"\u7d50\u675f\u7a0b\u5f0f");SetForegroundWindow(h);int c=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,h,nullptr);DestroyMenu(menu);if(c==1){ShowWindow(h,SW_SHOW);SetForegroundWindow(h);}if(c==2)DestroyWindow(h);}return 0;}
 if(m==WM_CLOSE){ShowWindow(h,SW_HIDE);return 0;}if(m==WM_DESTROY){saveCfg();UnregisterHotKey(h,1);Shell_NotifyIconW(NIM_DELETE,&nid);if(mouseHook)UnhookWindowsHookEx(mouseHook);if(panelBrush)DeleteObject(panelBrush);if(fieldBrush)DeleteObject(fieldBrush);DestroyWindow(overlayWnd);PostQuitMessage(0);return 0;}return DefWindowProcW(h,m,w,l);
}

int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int){
 SetProcessDPIAware();
 INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_BAR_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&ic);loadCfg();
 WNDCLASSEXW ow{sizeof(ow)};ow.hInstance=inst;ow.lpfnWndProc=OverlayProc;ow.lpszClassName=L"NoirSightOverlay";ow.hCursor=LoadCursorW(nullptr,IDC_ARROW);ow.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClassExW(&ow);
 int vx=GetSystemMetrics(SM_XVIRTUALSCREEN),vy=GetSystemMetrics(SM_YVIRTUALSCREEN),vw=GetSystemMetrics(SM_CXVIRTUALSCREEN),vh=GetSystemMetrics(SM_CYVIRTUALSCREEN);
 overlayWnd=CreateWindowExW(WS_EX_TOPMOST|WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"NoirSightOverlay",L"",WS_POPUP,vx,vy,vw,vh,nullptr,nullptr,inst,nullptr);SetLayeredWindowAttributes(overlayWnd,RGB(0,0,0),(BYTE)(255*cfg.alpha/100),LWA_COLORKEY);ShowWindow(overlayWnd,SW_SHOWNOACTIVATE);SetTimer(overlayWnd,1,16,nullptr);
 WNDCLASSEXW cw{sizeof(cw)};cw.hInstance=inst;cw.lpfnWndProc=ControlProc;cw.lpszClassName=L"NoirSightControl";cw.hCursor=LoadCursorW(nullptr,IDC_ARROW);cw.hIcon=LoadIconW(nullptr,IDI_APPLICATION);cw.hbrBackground=CreateSolidBrush(RGB(18,21,25));RegisterClassExW(&cw);
 controlWnd=CreateWindowExW(0,L"NoirSightControl",L"NOIR SIGHT - \u6e96\u5fc3\u8996\u89ba\u5de5\u4f5c\u5ba4",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,430,650,nullptr,nullptr,inst,nullptr);ShowWindow(controlWnd,SW_SHOW);UpdateWindow(controlWnd);
 mouseHook=SetWindowsHookExW(WH_MOUSE_LL,MouseProc,inst,0);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;
}
