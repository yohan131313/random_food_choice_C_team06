#define UNICODE
#define _UNICODE
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "restaurant.h"

#pragma comment(lib, "gdi32.lib")

#define FRAMES 100
#define ROWS 8
#define PI 3.14159265358979

static const COLORREF colors[6] = { RGB(255,120,120), RGB(255,185,90), RGB(250,220,90),
    RGB(120,200,140), RGB(100,180,240), RGB(175,145,230) };
static wchar_t names[6][128];
static double w[6], sum, target;
static int n, game, frame, win, start, rung[ROWS][5];
static float wayX[ROWS + 1];
static HWND hOwner;
static void (*done)(int);

static int colX(int i) { return 60 + i * 480 / (n - 1); }
static int rowY(int r) { return 130 + r * 45; }

/* 사다리에서 s번 세로줄로 출발하면 도착하는 줄 */
static int trace(int s)
{
    for (int r = 0; r < ROWS; r++) {
        if (s < n - 1 && rung[r][s]) s++;
        else if (s > 0 && rung[r][s - 1]) s--;
    }
    return s;
}

static void play(HWND h, int g)
{
    game = g;
    frame = 0;
    win = weightedRandom(w, n);   /* 당첨은 가중치 비율로 결정 */
    double before = 0;
    for (int i = 0; i < win; i++) before += w[i];

    /* 룰렛: 당첨 칸 안의 한 점이 위쪽 화살표에 멈추게 */
    double angle = (before + w[win] * (0.1 + 0.8 * rand() / RAND_MAX)) / sum * 360;
    target = 1800 + fmod(90 - angle + 720, 360);

    /* 사다리: 당첨 칸에 도착하는 출발점 찾기 */
    for (int r = 0; r < ROWS; r++)
        for (int i = 0; i < n - 1; i++)
            rung[r][i] = !(i && rung[r][i - 1]) && rand() % 2;
    for (int i = 0; i < n; i++) if (trace(i) == win) start = i;

    /* 핀볼: 랜덤 시작 위치에서 당첨 칸으로 튕기며 내려가는 경로 */
    double endX = 30 + (before + w[win] / 2) / sum * 540;
    double startX = 60.0 + (rand() % 481); /* 60 ~ 540 사이 랜덤 시작 */
    for (int k = 0; k <= ROWS; k++) {
        double t = (double)k / ROWS;
        double x = startX + (endX - startX) * t;
        if (k && k < ROWS) x += (rand() % 241 - 120) * (1 - t);
        if (k < ROWS) x = x < 45 ? 45 : x > 555 ? 555 : x;
        wayX[k] = (float)x;
    }
    wayX[ROWS] = (float)endX;
    SetTimer(h, 1, 30, NULL);
}

static void fill(HDC dc, int l, int t, int r, int b, COLORREF c)
{
    RECT rc = { l, t, r, b };
    HBRUSH br = CreateSolidBrush(c);
    FillRect(dc, &rc, br);
    DeleteObject(br);
}

static void circle(HDC dc, int x, int y, int r, COLORREF c)
{
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, c);
    Ellipse(dc, x - r, y - r, x + r, y + r);
}

static void label(HDC dc, int x, int y, const wchar_t* s)
{
    TextOutW(dc, x, y, s, (int)wcslen(s));
}

static void line(HDC dc, int x1, int y1, int x2, int y2)
{
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);
}

static void draw(HDC dc)
{
    double p = frame >= FRAMES ? 1.0 : (double)frame / FRAMES;
    wchar_t text[200];

    if (game == 1) {            /* 룰렛: 칸 크기 = 가중치 */
        double a = target * (1 - pow(1 - p, 3));
        for (int i = 0; i < n; i++) {
            double b = a + w[i] / sum * 360;
            SelectObject(dc, GetStockObject(DC_BRUSH));
            SetDCBrushColor(dc, colors[i]);
            Pie(dc, 100, 100, 500, 500,
                300 + (int)(1000 * cos(a * PI / 180)), 300 - (int)(1000 * sin(a * PI / 180)),
                300 + (int)(1000 * cos(b * PI / 180)), 300 - (int)(1000 * sin(b * PI / 180)));
            a = b;
        }
        POINT arrow[3] = { {285, 70}, {315, 70}, {300, 112} };
        SetDCBrushColor(dc, RGB(40, 40, 40));
        Polygon(dc, arrow, 3);
    }
    else if (game == 2) {       /* 사다리 */
        for (int i = 0; i < n; i++) {
            line(dc, colX(i), 100, colX(i), 490);
            fill(dc, colX(i) - 22, 495, colX(i) + 22, 525, colors[i]);
            swprintf(text, 200, L"%d", i + 1);
            label(dc, colX(i) - 5, 500, text);
        }
        for (int r = 0; r < ROWS; r++)
            for (int i = 0; i < n - 1; i++)
                if (rung[r][i]) line(dc, colX(i), rowY(r), colX(i + 1), rowY(r));
        /* 출발점부터 아래/옆으로 번갈아 이동 */
        double move = p * (ROWS * 2 + 1);
        int col = start, x = colX(start), y = 100;
        for (int s = 0; s <= ROWS * 2 && s < move; s++) {
            double f = move - s > 1 ? 1 : move - s;
            int r = s / 2, nx = x, ny = y;
            if (s % 2 == 0) ny = r < ROWS ? rowY(r) : 490;
            else {
                if (col < n - 1 && rung[r][col]) col++;
                else if (col > 0 && rung[r][col - 1]) col--;
                nx = colX(col);
            }
            x += (int)((nx - x) * f);
            y += (int)((ny - y) * f);
        }
        circle(dc, x, y, 12, RGB(230, 50, 50));
    }
    else if (game == 3) {       /* 핀볼: 바닥 칸 너비 = 가중치 */
        for (int r = 0; r < ROWS - 1; r++)
            for (int x = 60 + (r % 2) * 30; x < 560; x += 60)
                circle(dc, x, 140 + r * 45, 5, RGB(150, 150, 170));
        double left = 30;
        for (int i = 0; i < n; i++) {
            double right = left + w[i] / sum * 540;
            fill(dc, (int)left, 470, (int)right, 525, colors[i]);
            swprintf(text, 200, L"%d", i + 1);
            label(dc, (int)((left + right) / 2) - 5, 488, text);
            left = right;
        }
        double s = p * ROWS;
        int k = s >= ROWS ? ROWS - 1 : (int)s;
        double f = s - k;
        int x = (int)(wayX[k] + (wayX[k + 1] - wayX[k]) * f);
        int y = (int)(100 + (k + f) * 47 - sin(f * PI) * 22);
        circle(dc, x, y, 12, RGB(230, 50, 50));
    }

    label(dc, 620, 90, L"후보와 당첨 확률");
    for (int i = 0; i < n; i++) {
        fill(dc, 620, 128 + i * 55, 640, 148 + i * 55, colors[i]);
        swprintf(text, 200, L"%d. %.16ls", i + 1, names[i]);
        label(dc, 650, 126 + i * 55, text);
        swprintf(text, 200, L"%.1f%%", w[i] / sum * 100);
        label(dc, 650, 148 + i * 55, text);
    }
    if (game && frame >= FRAMES) {
        swprintf(text, 200, L"당첨: %ls", names[win]);
        label(dc, 40, 550, text);
    } else if (!game)
        label(dc, 40, 550, L"위에서 게임을 골라 주세요.");
}

static LRESULT CALLBACK GameProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        if (!game) play(h, LOWORD(wp));     /* 한 번만 추첨 */
        return 0;
    case WM_TIMER:
        frame++;
        InvalidateRect(h, NULL, FALSE);
        if (frame >= FRAMES + 50) {        /* 결과를 잠깐 보여주고 닫기 */
            KillTimer(h, 1);
            EnableWindow(hOwner, TRUE);
            DestroyWindow(h);
            done(win);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(h, &ps), mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, 884, 600);
        HGDIOBJ old = SelectObject(mem, bmp);
        fill(mem, 0, 0, 884, 600, RGB(255, 255, 255));
        SelectObject(mem, GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(mem, TRANSPARENT);
        HFONT font = CreateFontW(18, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                                 0, 0, CLEARTYPE_QUALITY, 0, L"맑은 고딕");
        HGDIOBJ oldFont = SelectObject(mem, font);
        draw(mem);
        BitBlt(hdc, 0, 0, 884, 600, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldFont);
        SelectObject(mem, old);
        DeleteObject(font);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_CLOSE:
        KillTimer(h, 1);
        EnableWindow(hOwner, TRUE);
        DestroyWindow(h);
        if (game && frame >= FRAMES) done(win);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

void openGameWindow(HWND owner, wchar_t list[][128], const double weight[],
                    int count, void (*onWin)(int))
{
    n = count;
    sum = 0;
    for (int i = 0; i < n; i++) {
        wcscpy(names[i], list[i]);
        w[i] = weight[i];
        sum += w[i];
    }
    game = frame = 0;
    hOwner = owner;
    done = onWin;

    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = GameProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"FoodGame";
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, 884, 600 };
    AdjustWindowRect(&rc, style, FALSE);
    HWND h = CreateWindowW(L"FoodGame", L"게임으로 정하기", style, CW_USEDEFAULT,
        CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, owner, NULL, inst, NULL);
    const wchar_t* titles[] = { L"룰렛", L"사다리타기", L"핀볼" };
    for (int i = 0; i < 3; i++)
        CreateWindowW(L"BUTTON", titles[i], WS_CHILD | WS_VISIBLE, 40 + i * 150, 18,
                      135, 42, h, (HMENU)(INT_PTR)(i + 1), inst, NULL);
    EnableWindow(owner, FALSE);
    ShowWindow(h, SW_SHOW);
}