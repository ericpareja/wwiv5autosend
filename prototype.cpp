//#include <OpenDoor.h>
#include "Prototype.h"
#include <string.h>
#if _MSC_VER
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int nCmdShow)
{
#else
int main(int argc, char** argv)
{
#endif

    Prototype p;
    int retval = 0;
    //#if _MSC_VER
    //    od_parse_cmd_line(lpszCmdLine);
    //#else
    //    od_parse_cmd_line(argc, argv);
    //#endif

    bool sublist=false;
    for (int i = 1; i < argc; i++) {
      if (strcasecmp(argv[i], "/sublist") == 0 || strcasecmp(argv[i], "-sublist") == 0) {
	sublist=true;
        break;
        }
    }
    //    od_init();
    if (sublist) {
      retval = p.run(2);
    } else {
      retval = p.run(1);
    }
    //    od_exit(retval, FALSE);
    return retval;
}
