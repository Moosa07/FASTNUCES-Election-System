#include "app.h"

int WINAPI WinMain(HINSTANCE instance,HINSTANCE previous,LPSTR commandLine,int showCommand){(void)previous;(void)commandLine;app_init();int gui_run(HINSTANCE,int);int result=gui_run(instance,showCommand);app_shutdown();return result;}
