#include "app.h"
#include <commctrl.h>
#include <stdio.h>

#define ID_LOGIN 1001
#define ID_REGISTER 1002
#define ID_USERNAME 1003
#define ID_PASSWORD 1004
#define ID_FULLNAME 1005
#define ID_LOGOUT 1006
#define ID_CAND_NAME 1010
#define ID_CAND_PARTY 1011
#define ID_CAND_POS 1012
#define ID_ADD_CAND 1013
#define ID_TOGGLE 1014
#define ID_RESET 1015
#define ID_VOTE_LIST 1016
#define ID_CAST 1017
#define ID_RESULTS 1018
#define ID_REGISTER_TAB 1019
#define CONTROL_ID(id) ((HMENU)(INT_PTR)(id))

static HWND g_main,g_username,g_password,g_fullname,g_candidateName,g_candidateParty,g_candidatePosition,g_loginPanel,g_adminPanel,g_voterPanel,g_voterList,g_results,g_status,g_castButton;

static char *get_text(HWND h,char *out,size_t len){GetWindowTextA(h,out,(int)len);return out;}
static void set_text(HWND h,const char *text){SetWindowTextA(h,text);}
static void message(const char *title,const char *text){MessageBoxA(g_main,text,title,MB_OK|MB_ICONINFORMATION);}

static void refresh_views(void){
    SendMessageA(g_voterList,LB_RESETCONTENT,0,0);
    SendMessageA(g_results,LB_RESETCONTENT,0,0);
    for(int i=0;i<g_candidateCount;++i){char line[256];snprintf(line,sizeof(line),"%d. %s | %s | %s",g_candidates[i].id,g_candidates[i].name,g_candidates[i].party,g_candidates[i].position);SendMessageA(g_voterList,LB_ADDSTRING,0,(LPARAM)line);snprintf(line,sizeof(line),"%s - %d vote(s)",g_candidates[i].name,g_candidates[i].voteCount);SendMessageA(g_results,LB_ADDSTRING,0,(LPARAM)line);}
    int voterCount=0;for(int i=0;i<g_userCount;++i)if(!g_users[i].isAdmin)++voterCount;
    char status[128];snprintf(status,sizeof(status),"Election: %s  |  Voters: %d  |  Votes: %d",g_electionOpen?"OPEN":"CLOSED",voterCount,g_voteCount);set_text(g_status,status);
    if(g_castButton&&g_currentUser>=0&&g_currentUser<g_userCount)
        EnableWindow(g_castButton,g_electionOpen&&!g_users[g_currentUser].isAdmin&&!g_users[g_currentUser].voted);
}

static void show_panels(void){
    ShowWindow(g_loginPanel,SW_HIDE);ShowWindow(g_adminPanel,SW_HIDE);ShowWindow(g_voterPanel,SW_HIDE);
    if(g_currentUser<0){ShowWindow(g_loginPanel,SW_SHOW);return;}
    if(g_users[g_currentUser].isAdmin){ShowWindow(g_adminPanel,SW_SHOW);}
    else{ShowWindow(g_voterPanel,SW_SHOW);refresh_views();}
}

static LRESULT CALLBACK WindowProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        g_status=CreateWindowA("STATIC","Election: CLOSED",WS_CHILD|WS_VISIBLE|SS_CENTER,0,0,780,30,h,NULL,NULL,NULL);
        g_loginPanel=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,0,30,780,640,h,NULL,NULL,NULL);
        CreateWindowA("STATIC","FAST-NUCES Election System",WS_CHILD|WS_VISIBLE|SS_CENTER,180,50,420,50,g_loginPanel,NULL,NULL,NULL);
        CreateWindowA("STATIC","Username",WS_CHILD|WS_VISIBLE,220,130,120,22,g_loginPanel,NULL,NULL,NULL);g_username=CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER,220,155,300,28,g_loginPanel,NULL,NULL,NULL);SendMessageA(g_username,EM_LIMITTEXT,MAX_USERNAME-1,0);
        CreateWindowA("STATIC","Password",WS_CHILD|WS_VISIBLE,220,195,120,22,g_loginPanel,NULL,NULL,NULL);g_password=CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_PASSWORD,220,220,300,28,g_loginPanel,NULL,NULL,NULL);SendMessageA(g_password,EM_LIMITTEXT,MAX_PASSWORD-1,0);
        CreateWindowA("STATIC","Full Name (registration)",WS_CHILD|WS_VISIBLE,220,260,180,22,g_loginPanel,NULL,NULL,NULL);g_fullname=CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER,220,285,300,28,g_loginPanel,NULL,NULL,NULL);SendMessageA(g_fullname,EM_LIMITTEXT,MAX_NAME-1,0);
        CreateWindowA("BUTTON","Login",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,220,330,140,38,g_loginPanel,CONTROL_ID(ID_LOGIN),NULL,NULL);
        CreateWindowA("BUTTON","Register Voter",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,380,330,140,38,g_loginPanel,CONTROL_ID(ID_REGISTER),NULL,NULL);

        g_adminPanel=CreateWindowA("STATIC","",WS_CHILD,0,30,780,640,h,NULL,NULL,NULL);
        CreateWindowA("BUTTON","Logout",WS_CHILD|WS_VISIBLE,650,20,100,30,g_adminPanel,CONTROL_ID(ID_LOGOUT),NULL,NULL);
        CreateWindowA("STATIC","Candidate Name",WS_CHILD|WS_VISIBLE,20,20,140,22,g_adminPanel,NULL,NULL,NULL);g_candidateName=CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER,20,45,180,28,g_adminPanel,NULL,NULL,NULL);SendMessageA(g_candidateName,EM_LIMITTEXT,MAX_NAME-1,0);
        CreateWindowA("STATIC","Party",WS_CHILD|WS_VISIBLE,220,20,140,22,g_adminPanel,NULL,NULL,NULL);g_candidateParty=CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER,220,45,180,28,g_adminPanel,NULL,NULL,NULL);SendMessageA(g_candidateParty,EM_LIMITTEXT,MAX_PARTY-1,0);
        CreateWindowA("STATIC","Position",WS_CHILD|WS_VISIBLE,420,20,140,22,g_adminPanel,NULL,NULL,NULL);g_candidatePosition=CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER,420,45,180,28,g_adminPanel,NULL,NULL,NULL);SendMessageA(g_candidatePosition,EM_LIMITTEXT,MAX_POSITION-1,0);
        CreateWindowA("BUTTON","Add Candidate",WS_CHILD|WS_VISIBLE,20,85,160,32,g_adminPanel,CONTROL_ID(ID_ADD_CAND),NULL,NULL);
        CreateWindowA("BUTTON","Open/Close Election",WS_CHILD|WS_VISIBLE,200,85,180,32,g_adminPanel,CONTROL_ID(ID_TOGGLE),NULL,NULL);
        CreateWindowA("BUTTON","Reset Election",WS_CHILD|WS_VISIBLE,400,85,160,32,g_adminPanel,CONTROL_ID(ID_RESET),NULL,NULL);
        CreateWindowA("STATIC","Candidates / Results",WS_CHILD|WS_VISIBLE,20,140,220,22,g_adminPanel,NULL,NULL,NULL);g_results=CreateWindowA("LISTBOX","",WS_CHILD|WS_VISIBLE|WS_BORDER|LBS_NOTIFY,20,165,700,250,g_adminPanel,CONTROL_ID(ID_RESULTS),NULL,NULL);

        g_voterPanel=CreateWindowA("STATIC","",WS_CHILD,0,30,780,640,h,NULL,NULL,NULL);
        CreateWindowA("BUTTON","Logout",WS_CHILD|WS_VISIBLE,650,20,100,30,g_voterPanel,CONTROL_ID(ID_LOGOUT),NULL,NULL);
        CreateWindowA("STATIC","Choose a candidate",WS_CHILD|WS_VISIBLE,20,20,220,22,g_voterPanel,NULL,NULL,NULL);g_voterList=CreateWindowA("LISTBOX","",WS_CHILD|WS_VISIBLE|WS_BORDER|LBS_NOTIFY,20,45,700,280,g_voterPanel,CONTROL_ID(ID_VOTE_LIST),NULL,NULL);
        g_castButton=CreateWindowA("BUTTON","Cast Vote",WS_CHILD|WS_VISIBLE,20,340,160,36,g_voterPanel,CONTROL_ID(ID_CAST),NULL,NULL);break;
    }
    case WM_COMMAND:{
        switch(LOWORD(wp)){
        case ID_LOGIN:{char u[MAX_USERNAME],p[MAX_PASSWORD];get_text(g_username,u,sizeof(u));get_text(g_password,p,sizeof(p));int i=app_login(u,p);if(i>=0){set_text(g_password,"");show_panels();refresh_views();}else message("Login Failed","Invalid username or password.");break;}
        case ID_REGISTER:{char u[MAX_USERNAME],p[MAX_PASSWORD],n[MAX_NAME];get_text(g_username,u,sizeof(u));get_text(g_password,p,sizeof(p));get_text(g_fullname,n,sizeof(n));if(app_register_voter(u,p,n))message("Registered","Voter account created.");else message("Registration Failed","Check that all fields are filled, the username is unique, and the data folder is writable.");break;}
        case ID_LOGOUT:g_currentUser=-1;show_panels();break;
        case ID_ADD_CAND:{char n[MAX_NAME],pa[MAX_PARTY],po[MAX_POSITION];get_text(g_candidateName,n,sizeof(n));get_text(g_candidateParty,pa,sizeof(pa));get_text(g_candidatePosition,po,sizeof(po));if(app_register_candidate(n,pa,po)){set_text(g_candidateName,"");set_text(g_candidateParty,"");set_text(g_candidatePosition,"");refresh_views();message("Candidate Added","Candidate registered successfully.");}else message("Candidate Not Added","Check that all candidate fields are filled and the data folder is writable.");break;}
        case ID_TOGGLE:if(election_set_open(!g_electionOpen))refresh_views();else message("Action Failed","Only the administrator can change election status, and the data must be writable.");break;
        case ID_RESET:{if(MessageBoxA(h,"Clear every vote and reset the election?","Confirm Reset",MB_YESNO|MB_ICONWARNING)==IDYES){if(election_reset())refresh_views();else message("Reset Failed","Only the administrator can reset the election, and the data must be writable.");}}break;
        case ID_CAST:{if(g_users[g_currentUser].voted){message("Vote Blocked","This account has already voted.");break;}int selected=(int)SendMessageA(g_voterList,LB_GETCURSEL,0,0);if(selected<0||selected>=g_candidateCount){message("Vote Blocked","Select a candidate first.");break;}if(app_cast_vote(g_currentUser,g_candidates[selected].id))message("Vote Recorded","Your vote was cast successfully.");else message("Vote Blocked","The election is closed, this account is ineligible, or the vote could not be saved. Check that the data folder is writable.");refresh_views();break;}
        }break;
    }
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }return DefWindowProcA(h,msg,wp,lp);
}

int gui_run(HINSTANCE instance,int nCmdShow){
    InitCommonControls();WNDCLASSA wc={0};wc.lpfnWndProc=WindowProc;wc.hInstance=instance;wc.lpszClassName="FastElectionClass";wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassA(&wc);
    g_main=CreateWindowExA(0,"FastElectionClass","FAST-NUCES Election System - Demo",WS_OVERLAPPEDWINDOW&~WS_THICKFRAME&~WS_MAXIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,800,700,NULL,NULL,instance,NULL);
    if(!g_main)return 1;
    ShowWindow(g_main,nCmdShow);
    UpdateWindow(g_main);
    MSG msg;
    while(GetMessageA(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}
    return (int)msg.wParam;
}
