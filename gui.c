/* 오늘은 뭐먹징 - GUI (restaurants.txt 를 읽어서 보여줌) */
#define UNICODE
#define _UNICODE
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "restaurant.h"
#include "fetch.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

void openGameWindow(HWND owner, wchar_t list[][128], const double weight[],
                    int count, void (*onWin)(int));

#define DATA_FILE "restaurants.txt"
enum { ID_SEARCH = 100, ID_CAT, ID_DIST, ID_FAV, ID_LIST,
       ID_PICK, ID_STAR, ID_MAP, ID_GAME };
#define ORANGE RGB(255, 111, 60)

static Restaurant all[MAX_RESTAURANTS], shown[MAX_RESTAURANTS];
static int allIdx[MAX_RESTAURANTS];   /* shown[i] 가 all 의 몇 번째인지 */
static int total, shownCount, winner = -1, ticks;
static HWND hMain, hBanner, hSearch, hCat, hDist, hFav, hList, hCount;
static HFONT font, bigFont;
static HBRUSH orangeBrush, whiteBrush;

static const wchar_t* catNames[] = { L"한식", L"중식", L"일식·돈까스", L"양식",
                                     L"치킨", L"피자", L"분식", L"기타" };
static const int catFilter[] = { -1, KOREAN, CHINESE, JAPANESE, CHICKEN, PIZZA, SNACK, ETC };
static const int distFilter[] = { 0, 500, 1000, 1500, 3000 };

/* UTF-8(수집 프로그램 저장 형식) -> 유니코드, 실패하면 CP949 */
static void toWide(const char* s, wchar_t* out, int n)
{
    out[0] = 0;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, out, n))
        MultiByteToWideChar(949, 0, s, -1, out, n);
    out[n - 1] = 0;
}

static int byDistance(const void* a, const void* b)
{
    return ((const Restaurant*)a)->distance - ((const Restaurant*)b)->distance;
}

/* 즐겨찾기 2.0, 나머지 1.0 */
static double weightOf(const Restaurant* r)
{
    return r->isFavorite ? 2.0 : 1.0;
}

static void loadData(void)
{
    FILE* fp = fopen(DATA_FILE, "r");
    if (fp) fclose(fp);
    else {  /* 현재 폴더에 없으면 exe 폴더에서 찾기 */
        char path[MAX_PATH];
        GetModuleFileNameA(NULL, path, MAX_PATH);
        char* slash = strrchr(path, '\\');
        if (slash) { *slash = 0; SetCurrentDirectoryA(path); }
    }
    total = loadRestaurantsFromFile(DATA_FILE, all, MAX_RESTAURANTS);
    for (int i = 0; i < total; i++) {   /* 이름의 u0026 -> & */
        char* p;
        while ((p = strstr(all[i].name, "u0026")) != NULL) {
            *p = '&';
            memmove(p + 1, p + 5, strlen(p + 5) + 1);
        }
    }
    qsort(all, total, sizeof(Restaurant), byDistance);
}

static void setCell(int row, int col, const wchar_t* text)
{
    ListView_SetItemText(hList, row, col, (LPWSTR)text);
}

static void refreshList(void)
{
    wchar_t key[100], name[128], addr[256], buf[100];
    GetWindowTextW(hSearch, key, 100);
    int cat = catFilter[SendMessageW(hCat, CB_GETCURSEL, 0, 0)];
    int dist = distFilter[SendMessageW(hDist, CB_GETCURSEL, 0, 0)];
    int favOnly = SendMessageW(hFav, BM_GETCHECK, 0, 0) == BST_CHECKED;

    SendMessageW(hList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(hList);
    shownCount = 0;
    for (int i = 0; i < total; i++) {
        Restaurant* r = &all[i];
        toWide(r->name, name, 128);
        if (cat >= 0 && (int)r->category != cat) continue;
        if (dist && r->distance > dist) continue;
        if (favOnly && !r->isFavorite) continue;
        if (key[0] && !wcsstr(name, key)) continue;

        int row = shownCount;
        LVITEMW item = { 0 };
        item.mask = LVIF_TEXT;
        item.iItem = row;
        item.pszText = r->isFavorite ? L"★" : L"";
        ListView_InsertItem(hList, &item);
        setCell(row, 1, name);
        setCell(row, 2, (r->category >= 0 && r->category < CATEGORY_COUNT)
                        ? catNames[r->category] : L"기타");
        swprintf(buf, 100, L"%dm", r->distance);
        setCell(row, 3, buf);
        toWide(r->address, addr, 256);
        setCell(row, 4, addr);
        allIdx[row] = i;
        shown[shownCount++] = *r;
    }
    SendMessageW(hList, WM_SETREDRAW, TRUE, 0);
    swprintf(buf, 100, L"전체 %d곳 중 %d곳 표시", total, shownCount);
    SetWindowTextW(hCount, buf);
}

static int selectedRow(void)
{
    return ListView_GetNextItem(hList, -1, LVNI_SELECTED);
}

static void openMap(int row)
{
    wchar_t url[320];
    if (row < 0) {
        MessageBoxW(hMain, L"목록에서 음식점을 먼저 선택해 주세요.", L"알림", MB_OK);
        return;
    }
    toWide(shown[row].placeUrl, url, 320);
    if (wcsncmp(url, L"http", 4) == 0)
        ShellExecuteW(hMain, L"open", url, NULL, NULL, SW_SHOWNORMAL);
}

static void finishPick(void)
{
    wchar_t name[128], msg[300];
    toWide(shown[winner].name, name, 128);
    ListView_SetItemState(hList, winner, LVIS_SELECTED | LVIS_FOCUSED,
                          LVIS_SELECTED | LVIS_FOCUSED);
    ListView_EnsureVisible(hList, winner, FALSE);
    swprintf(msg, 300, L"오늘은 「%ls」 어때요?", name);
    SetWindowTextW(hBanner, msg);
    swprintf(msg, 300, L"%ls (%dm)\n\n여기로 갈까요? 카카오맵을 열어 드려요.",
             name, shown[winner].distance);
    if (MessageBoxW(hMain, msg, L"추천 결과", MB_YESNO) == IDYES) {
        openMap(winner);
    }
}

static int picked[6];   /* 게임 후보의 shown[] 번호 */

static void onGameWin(int k)
{
    winner = picked[k];
    finishPick();
}

/* 후보 최대 6곳: 즐겨찾기 먼저(최대 3곳), 나머지는 무작위 */
static void startGame(void)
{
    static int order[MAX_RESTAURANTS];
    wchar_t names[6][128];
    double weights[6];
    int n = shownCount < 6 ? shownCount : 6, fav = 0;
    if (n < 2) {
        MessageBoxW(hMain, L"후보가 두 곳 이상 필요해요.", L"알림", MB_OK);
        return;
    }
    for (int i = 0; i < shownCount; i++) order[i] = i;
    for (int i = shownCount - 1; i > 0; i--) {
        int j = rand() % (i + 1), t = order[i];
        order[i] = order[j]; order[j] = t;
    }
    for (int i = 0; i < shownCount && fav < 3 && fav < n; i++)
        if (shown[order[i]].isFavorite) {
            int t = order[fav]; order[fav++] = order[i]; order[i] = t;
        }
    for (int i = 0; i < n; i++) {
        Restaurant* r = &shown[picked[i] = order[i]];
        toWide(r->name, names[i], 128);
        weights[i] = weightOf(r);
    }
    openGameWindow(hMain, names, weights, n, onGameWin);
}

static HWND make(const wchar_t* cls, const wchar_t* text, DWORD style,
                 int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowW(cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                           hMain, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    return c;
}

static void createControls(void)
{
    hBanner = make(L"STATIC", L"오늘은 뭐먹징?", SS_CENTER | SS_CENTERIMAGE, 0, 0, 944, 84, 0);
    SendMessageW(hBanner, WM_SETFONT, (WPARAM)bigFont, TRUE);

    make(L"STATIC", L"이름 검색", 0, 20, 100, 100, 20, 0);
    hSearch = make(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 20, 122, 260, 28, ID_SEARCH);
    make(L"STATIC", L"음식 종류", 0, 300, 100, 100, 20, 0);
    hCat = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 300, 122, 180, 300, ID_CAT);
    const wchar_t* cats[] = { L"전체", L"한식", L"중식", L"일식·돈까스", L"치킨", L"피자", L"분식", L"기타" };
    for (int i = 0; i < 8; i++) SendMessageW(hCat, CB_ADDSTRING, 0, (LPARAM)cats[i]);
    make(L"STATIC", L"거리", 0, 500, 100, 100, 20, 0);
    hDist = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 500, 122, 150, 300, ID_DIST);
    const wchar_t* dists[] = { L"전체", L"500m 이내", L"1km 이내", L"1.5km 이내", L"3km 이내" };
    for (int i = 0; i < 5; i++) SendMessageW(hDist, CB_ADDSTRING, 0, (LPARAM)dists[i]);
    SendMessageW(hCat, CB_SETCURSEL, 0, 0);
    SendMessageW(hDist, CB_SETCURSEL, 0, 0);
    hFav = make(L"BUTTON", L"즐겨찾기만 보기", BS_AUTOCHECKBOX | WS_TABSTOP, 675, 122, 200, 28, ID_FAV);

    hList = make(WC_LISTVIEWW, L"", WS_BORDER | WS_TABSTOP | LVS_REPORT |
                 LVS_SINGLESEL | LVS_SHOWSELALWAYS, 20, 166, 904, 370, ID_LIST);
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    const wchar_t* heads[] = { L"★", L"음식점", L"종류", L"거리", L"주소" };
    const int widths[] = { 40, 280, 110, 75, 375 };
    for (int i = 0; i < 5; i++) {
        LVCOLUMNW col = { 0 };
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = (LPWSTR)heads[i];
        col.cx = widths[i];
        ListView_InsertColumn(hList, i, &col);
    }
    hCount = make(L"STATIC", L"", 0, 20, 546, 400, 22, 0);

    make(L"BUTTON", L"랜덤 추천", BS_OWNERDRAW | WS_TABSTOP, 20, 576, 240, 50, ID_PICK);
    make(L"BUTTON", L"★ 즐겨찾기 추가/해제", BS_OWNERDRAW | WS_TABSTOP, 272, 576, 240, 50, ID_STAR);
    make(L"BUTTON", L"카카오맵 열기", BS_OWNERDRAW | WS_TABSTOP, 524, 576, 200, 50, ID_MAP);
    make(L"BUTTON", L"게임으로 정하기", BS_OWNERDRAW | WS_TABSTOP, 736, 576, 188, 50, ID_GAME);
}

static void onCommand(int id, int code)
{
    if ((id == ID_SEARCH && code == EN_CHANGE) || (id == ID_CAT && code == CBN_SELCHANGE) ||
        (id == ID_DIST && code == CBN_SELCHANGE) || (id == ID_FAV && code == BN_CLICKED)) {
        if (hList && !ticks) refreshList();
        return;
    }
    if (ticks) return;              /* 추첨 중에는 버튼 무시 */

    if (id == ID_PICK) {
        static double ws[MAX_RESTAURANTS];
        for (int i = 0; i < shownCount; i++) ws[i] = weightOf(&shown[i]);
        winner = weightedRandom(ws, shownCount);
        if (winner < 0) {
            MessageBoxW(hMain, L"조건에 맞는 음식점이 없어요.", L"알림", MB_OK);
            return;
        }
        ticks = 18;
        SetTimer(hMain, 1, 80, NULL);
    }
    else if (id == ID_STAR) {
        int row = selectedRow();
        if (row < 0) {
            MessageBoxW(hMain, L"목록에서 음식점을 먼저 선택해 주세요.", L"알림", MB_OK);
            return;
        }
        all[allIdx[row]].isFavorite = !all[allIdx[row]].isFavorite;
        saveRestaurantsToFile(DATA_FILE, all, total);
        refreshList();
    }
    else if (id == ID_MAP) openMap(selectedRow());
    else if (id == ID_GAME) startGame();
}

static LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        onCommand(LOWORD(wp), HIWORD(wp));
        return 0;

    case WM_TIMER:
        if (--ticks > 0) {
            wchar_t name[128];
            toWide(shown[rand() % shownCount].name, name, 128);
            SetWindowTextW(hBanner, name);
        } else {
            KillTimer(hwnd, 1);
            finishPick();
        }
        return 0;

    case WM_NOTIFY: {
        NMHDR* n = (NMHDR*)lp;
        if (n->idFrom == ID_LIST && n->code == NM_DBLCLK) openMap(selectedRow());
        break;
    }
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        if ((HWND)lp == hBanner) {
            SetBkColor((HDC)wp, ORANGE);
            SetTextColor((HDC)wp, RGB(255, 255, 255));
            SetBkMode((HDC)wp, OPAQUE);
            return (LRESULT)orangeBrush;
        }
        return (LRESULT)whiteBrush;

    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* d = (DRAWITEMSTRUCT*)lp;
        wchar_t text[60];
        GetWindowTextW(d->hwndItem, text, 60);
        HBRUSH b = CreateSolidBrush((d->itemState & ODS_SELECTED) ? RGB(200, 75, 35)
                     : d->CtlID == ID_PICK ? ORANGE : RGB(55, 60, 75));
        FillRect(d->hDC, &d->rcItem, b);
        DeleteObject(b);
        SetBkMode(d->hDC, TRANSPARENT);
        SetTextColor(d->hDC, RGB(255, 255, 255));
        DrawTextW(d->hDC, text, -1, &d->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return TRUE;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int runGUI(HINSTANCE inst, int show)
{
    srand((unsigned)time(NULL));

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    font = CreateFontW(18, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                       0, 0, CLEARTYPE_QUALITY, 0, L"맑은 고딕");
    bigFont = CreateFontW(32, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                          0, 0, CLEARTYPE_QUALITY, 0, L"맑은 고딕");
    orangeBrush = CreateSolidBrush(ORANGE);
    whiteBrush = CreateSolidBrush(RGB(255, 255, 255));

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = MainProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = whiteBrush;
    wc.lpszClassName = L"FoodMain";
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 944, 646 };
    AdjustWindowRect(&rc, style, FALSE);
    hMain = CreateWindowW(wc.lpszClassName, L"오늘은 뭐먹징?", style,
                          CW_USEDEFAULT, CW_USEDEFAULT,
                          rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, inst, NULL);
    if (!hMain) {
        printf("CreateWindowW failed. Error code: %lu\n", GetLastError());
        return 1;
    }

    createControls();
    loadData();
    refreshList();
    ShowWindow(hMain, show);
    if (total == 0)
        MessageBoxW(hMain, L"restaurants.txt 를 찾지 못했어요.\n"
                    L"실행 파일(또는 프로젝트) 폴더에 넣어 주세요.", L"알림", MB_ICONWARNING);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0)
        if (!IsDialogMessageW(hMain, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    return 0;
}