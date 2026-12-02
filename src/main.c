#include "app.h"

int WINAPI WinMain(HINSTANCE instance,HINSTANCE previous,LPSTR commandLine,int showCommand){(void)previous;(void)commandLine;if(!app_init()){MessageBoxA(NULL,"The election data could not be loaded. Check the data folder and restart the application.","FAST-NUCES Election System",MB_OK|MB_ICONERROR);return 1;}int gui_run(HINSTANCE,int);int result=gui_run(instance,showCommand);if(!app_shutdown())MessageBoxA(NULL,"Election data could not be saved. Check the data folder and available disk space.","FAST-NUCES Election System",MB_OK|MB_ICONERROR);return result;}
