#include <windows.h>
#include <stdio.h>
static HWND w; static volatile LONG n, stop, i; static volatile DWORD t, worst;
static DWORD CALLBACK report(void *a){ DWORD d; Sleep(12000); d=GetTickCount()-t; printf("%ld moves, longest finished %lu ms, the last one runs for %lu ms, %ld attributes\n",i,worst,d,n); fflush(stdout); TerminateProcess(GetCurrentProcess(),0); return 0; }
static DWORD CALLBACK th(void *a){ int i=0; while(!stop){ SetLayeredWindowAttributes(w,0,100+(++i%100),LWA_ALPHA); InterlockedIncrement(&n); Sleep(1);} return 0;}
int main(int c,char**v){ DWORD e, d; MSG m; WNDCLASSW k={.lpfnWndProc=DefWindowProcW,.lpszClassName=L"i",.hbrBackground=(HBRUSH)6}; RegisterClassW(&k);
 w=CreateWindowExW(WS_EX_LAYERED,L"i",L"i",WS_OVERLAPPEDWINDOW|WS_VISIBLE,50,50,500,400,0,0,0,0); SetLayeredWindowAttributes(w,0,200,LWA_ALPHA);
 for(i=0;i<atoi(v[1]);i++) CreateThread(0,0,th,0,0,0);
 CreateThread(0,0,report,0,0,0);
 for(i=0,e=GetTickCount()+60000;(int)(e-GetTickCount())>0;i++){ t=GetTickCount(); SetWindowPos(w,0,50+i%50,50,500+i%30,400,SWP_NOZORDER|SWP_NOACTIVATE); d=GetTickCount()-t; if(d>worst)worst=d; {int j; for(j=0;j<20&&PeekMessageW(&m,0,0,0,1);j++)DispatchMessageW(&m);}} 
 stop=1; printf("%d moves, longest %lu ms, %ld attributes\n",i,worst,n); fflush(stdout); ExitProcess(0);}
