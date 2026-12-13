#include <windows.h>

int runGUI(HINSTANCE hInstance, int nCmdShow);

#if defined(_WIN32) && (defined(UNICODE) || defined(_UNICODE))
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
    (void)hPrevInstance;
    (void)pCmdLine;
    return runGUI(hInstance, nCmdShow);
}
#endif

#if defined(_WIN32)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    (void)hPrevInstance;
    (void)lpCmdLine;
    return runGUI(hInstance, nCmdShow);
}
#endif

int main(void)
{
    return runGUI(GetModuleHandleA(NULL), SW_SHOW);
}

