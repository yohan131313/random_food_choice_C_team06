<<<<<<< HEAD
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

=======
// 식당 룰렛 | 1. 게임 진행   2. 맵과 충돌   3. 한글과 버튼   4. 식당 목록   5. 경기 화면
#include "raylib.h"
#include "restaurant.h"
#include <math.h>
#include <limits.h>
#include <time.h>

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
enum { WIDTH = 720, HEIGHT = 900, FINISH = 776, BALL_R = 12, RAIL_R = 8, PER_GROUP = 4, PIN_R = 7 };
static const float DT = 1.0f / 180.0f, GRAVITY = 820;
static const Color night = {14, 15, 42, 255}, panel = {38, 41, 81, 255};
static const Color mint = {75, 233, 202, 255}, gold = {255, 206, 89, 255};
static const Color soft = {199, 206, 240, 255};
static const Color colors[] = {
    {255,91,129,255}, {255,200,67,255}, {29,235,206,255}, {172,141,255,255}
};

typedef struct {
    Vector2 p, v;             // 위치와 속도
    int shop;                 // 이 구슬을 가진 식당의 원본 번호
    Color color;
} Ball;

static enum { MENU, RACING, RESULT, HISTORY } screen;
static bool weighted;
static enum { READY, SAVED, FAILED } record;
static Shop shops[MAX_RESTAURANTS];
static Options filter;
static int loaded, skipped, ids[MAX_RESTAURANTS], count, page;
static Ball balls[PER_GROUP * 4];  // 식당 한 곳당 최대 4개
static int ballCount, group, groups, first, last;
static int tick, winner, bestTime, ties;
static float elapsed;

// 1. 게임 진행 | 식당 순서와 구슬 자리를 무작위로 섞습니다.
static void checkCollisions(void);

static int takeRandom(int list[], int end) {
    int k = GetRandomValue(0, end);
    int value = list[k];
    list[k] = list[end];
    list[end] = value;
    return value;
}

static void beginGroup(void) {
    first = group * count / groups;
    last = (group + 1) * count / groups;
    tick = ballCount = 0;
    int slots[COUNT(balls)];  // 식당마다 구슬 수만큼 번호를 담습니다.
    for (int i = first; i < last; i++) {
        int copies = marbleCount(&shops[ids[i]]);
        for (int j = 0; j < copies; j++) slots[ballCount++] = i;
    }

    float gap = ballCount > 1 ? fminf(96, 446.0f / (ballCount-1)) : 0;
    for (int i = ballCount - 1; i >= 0; i--) {
        int slot = takeRandom(slots, i);
        float x = 360 + (i - (ballCount - 1) / 2.0f) * gap;
        balls[i] = (Ball){ .shop = ids[slot], .color = colors[slot - first],
                           .p = {x, 132}, .v = {GetRandomValue(-95, 95), 0} };
    }
}

static void startRace(void) {
    if (count == 0) return;
    for (int i = count - 1; i > 0; i--) takeRandom(ids, i);
    groups = (count + PER_GROUP - 1) / PER_GROUP;
    group = 0;
    elapsed = 0;
    bestTime = INT_MAX;
    weighted = false;
    record = READY;
    beginGroup();
    screen = RACING;
}

// 점 p에서 방향 n을 따라 거리만큼 이동합니다.
static Vector2 offset(Vector2 p, Vector2 n, float distance) {
    return (Vector2){p.x + n.x*distance, p.y + n.y*distance};
}

// 1/180초만큼 움직이고, 구슬이 결승선을 통과하면 조별 최고 기록을 비교합니다.
static void step(void) {
    tick++;
    for (int i = 0; i < ballCount; i++) {
        Ball *b = &balls[i];
        b->v.y += GRAVITY * DT;
        b->p = offset(b->p, b->v, DT);
    }
    for (int pass = 0; pass < 2; pass++) checkCollisions();

    bool arrived = false;
    for (int i = 0; i < ballCount; i++) {
        if (balls[i].p.y < FINISH) continue;
        arrived = true;
        if (tick > bestTime) continue;
        if (tick < bestTime) ties = 0;
        bestTime = tick;
        ties++;  // 같은 순간에 통과한 구슬은 모두 같은 확률로 뽑습니다.
        if (ties == 1 || GetRandomValue(1, ties) == 1) winner = balls[i].shop;
    }
    if (arrived) {
        group++;
        if (group < groups) beginGroup();
        else screen = RESULT;
    } else if (tick > 20 * 180) beginGroup();  // 20초간 막히면 이 조만 다시 출발
}

// 2. 벽과 장애물의 좌표를 충돌 계산과 그리기에 함께 씁니다.
typedef struct { Vector2 a, b; } Rail;
typedef struct { Vector2 center; float radius; } Bumper;
static const Rail rails[] = {
    {{ 42, 160}, {114,  88}}, {{114,  88}, {606,  88}}, {{606,  88}, {678, 160}},
    {{ 42, 160}, { 42, 612}}, {{678, 160}, {678, 612}},
    {{ 42, 612}, {152, 708}}, {{678, 612}, {568, 708}},
    {{152, 708}, {290, 766}}, {{568, 708}, {430, 766}},
    {{290, 766}, {290, 814}}, {{430, 766}, {430, 814}},
    {{ 42, 321}, {155, 381}}, {{678, 321}, {565, 381}},
    {{304, 509}, {226, 546}}, {{416, 509}, {494, 546}}
};
static const Bumper bumpers[] = { {{360,379},36}, {{161,462},31}, {{559,462},31} };
static Vector2 pins[80];
static int pinCount;

static void makeMap(void) {
    // 한 줄의 시작 x좌표, y좌표, 핀 수입니다. 핀 간격은 66입니다.
    const int rows[][3] = {
        {96,190,9}, {129,241,8}, {96,292,9}, {228,352,1}, {492,352,1},
        {281,396,1}, {439,396,1}, {95,420,1}, {625,420,1}, {228,458,5},
        {96,534,2}, {558,534,2}, {96,600,9}, {195,650,6}, {261,700,4}
    };
    pinCount = 0;
    for (int i = 0; i < COUNT(rows); i++)
        for (int j = 0; j < rows[i][2] && pinCount < COUNT(pins); j++)
            pins[pinCount++] = (Vector2){rows[i][0] + 66*j, rows[i][1]};
}

static Vector2 nearest(Vector2 p, Rail wall) {
    Vector2 a = wall.a;
    Vector2 v = {wall.b.x - a.x, wall.b.y - a.y};
    float length2 = v.x*v.x + v.y*v.y;
    if (length2 == 0) return a;
    float t = ((p.x-a.x)*v.x + (p.y-a.y)*v.y) / length2;
    return offset(a, v, fminf(1, fmaxf(0, t)));
}

// 고정된 장애물은 구슬만 밀고, 움직이는 두 구슬은 반씩 밀어냅니다.
static void collide(Ball *a, Vector2 center, float radius, float rebound, Ball *other) {
    float x = a->p.x - center.x, y = a->p.y - center.y;
    float reach = BALL_R + radius;
    float d2 = x*x + y*y;
    if (d2 >= reach*reach) return;
    float d = sqrtf(d2);
    Vector2 n = other ? (Vector2){-1,0} : (Vector2){0,-1};
    if (d > 0) n = (Vector2){x/d, y/d};

    if (other) {
        float push = (reach-d) / 2;
        a->p = offset(a->p, n, push);
        other->p = offset(other->p, n, -push);
    } else a->p = offset(center, n, reach);

    Vector2 v = other ? other->v : (Vector2){0};
    float speed = (a->v.x-v.x)*n.x + (a->v.y-v.y)*n.y;
    if (speed >= 0) return;  // 이미 멀어지는 중
    float impulse = -(1 + rebound)*speed;
    if (other) impulse /= 2;
    a->v = offset(a->v, n, impulse);
    if (other) other->v = offset(other->v, n, -impulse);
    else if (fabsf(a->v.x) < 1 && fabsf(a->v.y) < 8) a->v.x = x < 0 ? -8 : 8;
}

static void checkCollisions(void) {
    for (int i = 0; i < ballCount; i++) {
        Ball *b = &balls[i];
        for (int j = i+1; j < ballCount; j++) collide(b, balls[j].p, BALL_R, 0.72f, &balls[j]);
        for (int j = 0; j < COUNT(rails); j++) collide(b, nearest(b->p, rails[j]), RAIL_R, 0.46f, NULL);
        for (int j = 0; j < pinCount; j++) collide(b, pins[j], PIN_R, 0.58f, NULL);
        for (int j = 0; j < COUNT(bumpers); j++)
            collide(b, bumpers[j].center, bumpers[j].radius, 0.91f, NULL);
    }
}

// 3. 한글과 버튼 | 메뉴와 현재 식당에 쓰이는 문자만 불러옵니다.
static Font font;
static Vector2 mouse;
static bool click;

static void addLetters(const char *s, int codes[], int *n) {
    while (*s && *n < 4096) {
        int bytes;
        int ch = GetCodepointNext(s, &bytes);
        s += bytes;
        if (ch < 127) continue;
        int i = 95;
        while (i < *n && codes[i] != ch) i++;
        if (i == *n) codes[(*n)++] = ch;
    }
}

static void reload(void) {
    loaded = loadRestaurants("restaurants.tsv", shops, &skipped);
    page = 0;
    int codes[4096], n = 0;
    for (int i = 32; i <= 126; i++) codes[n++] = i;
    // 메뉴 문구에 새 글자를 넣을 때는 이 목록에도 추가하세요.
    addLetters("·★가개거건검겨격결곳과교구권근기내누는늘니다단당더돼된됩든러렛력로록료룰류르를리만맞먹면모목문뭐반별보뷰뽑사산색서선세수슬습시식신실쓰어없었에여열영예오와완외요원으은을음의이인일읽있작장저전점정제조종중즐지쪽참찾천체초최추치택파패폴하학한할했행화확후", codes, &n);
    for (int i = 0; i < CATEGORY_COUNT; i++) addLetters(categoryName[i], codes, &n);
    addLetters(filter.team.base_location, codes, &n);
    addLetters("학교 정문", codes, &n);
    for (int i = 0; i < historyCount; i++) addLetters(history[i].name, codes, &n);
    for (int i = 0; i < loaded; i++) {
        const Restaurant *r = &shops[i].info;
        addLetters(TextFormat("%s%s%s", r->name, r->address, shops[i].categoryText), codes, &n);
    }
    if (font.texture.id) UnloadFont(font);
    const char *path = FileExists("korean.ttf") ? "korean.ttf" : "C:/Windows/Fonts/malgun.ttf";
    font = LoadFontEx(path, 36, codes, n);
    if (!IsFontValid(font) || font.texture.id == GetFontDefault().texture.id) font = (Font){0};
    if (font.texture.id) SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
}

// 글자의 중심을 x에 맞춥니다. 긴 상호명은 칸 너비에 맞춰 줄입니다.
static void label(const char *s, int x, int y, int size, int width, Color color) {
    float w = MeasureTextEx(font, s, size, 0).x;
    float scale = w > width ? width / w : 1;
    DrawTextEx(font, s, (Vector2){x - w*scale/2, y}, size*scale, 0, color);
}

static bool button(int x, int y, int w, const char *s, bool selected, int key) {
    Rectangle box = {x, y, w, 46};
    bool hover = CheckCollisionPointRec(mouse, box);
    Color bg = hover ? (Color){65, 70, 127, 255} : panel;
    DrawRectangleRounded(box, 0.42f, 8, selected ? gold : bg);
    label(s, x + w/2, y + 9, 25, w - 12, selected ? night : WHITE);
    return (hover && click) || (key && IsKeyPressed(key));
}

// 메뉴와 결과 화면에서 같은 버튼을 사용합니다.
static void playButtons(void) {
    const char *title = screen == MENU ? "SPACE   룰렛 시작" : "SPACE   다시 뽑기";
    bool play = button(32, 820, 242, count ? title : "참가 식당 없음", count > 0, KEY_SPACE);
    bool suggest = button(286, 820, 200, "W   가중치 추천", false, KEY_W);
    if (play) startRace();
    else if (count && suggest) {
        int id = recommendRestaurant(shops, ids, count);
        if (id < 0) return;
        winner = id;
        weighted = true;
        record = READY;
        ballCount = 0;
        screen = RESULT;
    }
}

// 버튼을 누르면 다음 값으로 넘어가고 마지막에는 처음으로 돌아옵니다.
static double nextOption(double value, const double options[4]) {
    for (int i = 0; i < 3; i++)
        if (value == options[i]) return options[i+1];
    return options[0];
}

// 4. 식당 목록 | 검색 규칙은 restaurant.c와 settings_filter.c에서 처리합니다.
static void chooseFilters(void) {
    label("음식 종류를 여러 개 선택할 수 있어요", 212, 101, 21, 360, soft);
    if (button(32, 140, 124, "전체", allCategories(&filter), 0)) {
        for (int k = 0; k < CATEGORY_COUNT; k++) *categoryFlag(&filter, k) = 0;
        page = 0;
    }
    const int cats[] = {CAT_KOREAN, CAT_CHINESE, CAT_JAPANESE, CAT_WESTERN,
                        CAT_DONKATSU, CAT_CHICKEN, CAT_PIZZA, CAT_SNACK, CAT_ETC};
    for (int i = 0; i < COUNT(cats); i++) {
        int *flag = categoryFlag(&filter, cats[i]);
        int x = 32 + (i+1)%5*133, y = 140 + (i+1)/5*54;
        if (button(x, y, 124, categoryName[cats[i]], *flag, 0)) {
            *flag = !*flag;
            page = 0;
        }
    }
    FilterSettings *f = &filter.team;
    int d = f->max_distance, p = filter.maxBudget;
    double r = f->min_rating;
    if (button(32, 271, 157, d < 0 ? "거리 전체" : TextFormat("%d m 이내", d), false, 0))
        f->max_distance = (int)nextOption(d, (double[]){500, 1000, 1500, -1});
    if (button(198, 271, 157, r == 0 ? "별점 전체" : TextFormat("별점 %.1f +", r), r > 0, 0))
        f->min_rating = nextOption(r, (double[]){0, 3.5, 4.0, 4.5});
    if (button(364, 271, 157, filter.favoriteOnly ? "즐겨찾기만" : "모든 식당", filter.favoriteOnly, 0))
        filter.favoriteOnly = !filter.favoriteOnly;
    if (button(530, 271, 157, p < 0 ? "예산 전체" : TextFormat("%d원 이하", p), p >= 0, 0))
        filter.maxBudget = (int)nextOption(p, (double[]){10000, 15000, 20000, -1});
    if (click && mouse.y >= 271 && mouse.y <= 317) page = 0;
}

// 식당 목록은 한 번에 네 곳씩 표시합니다. 다른 쪽의 식당도 모두 참가합니다.
static void drawCandidates(void) {
    count = collectRestaurants(shops, loaded, &filter, ids);
    int pages = (count + 3) / 4;
    if (pages > 1) {
        float wheel = GetMouseWheelMove();
        if (button(544, 337, 68, "<", false, KEY_LEFT) || wheel > 0) page--;
        if (button(620, 337, 68, ">", false, KEY_RIGHT) || wheel < 0) page++;
    }
    if (page < 0 || pages == 0) page = 0;
    else if (page >= pages) page = pages - 1;
    label(TextFormat("후보 %d곳", count), 100, 345, 27, 136, mint);
    if (pages > 1) label(TextFormat("%d / %d 쪽", page+1, pages), 438, 349, 21, 155, soft);
    for (int j = 0; j < 4 && page*4+j < count; j++) {
        Shop *shop = &shops[ids[page*4+j]];
        int y = 398 + j*84;
        DrawRectangleRounded((Rectangle){32,y,656,76}, 0.25f, 8, panel);
        if (shop->info.is_favorite) label("★", 61, y+9, 24, 28, gold);
        label(shop->info.name, 222, y+7, 26, 288, WHITE);
        label(TextFormat("%.0f m   /   %.1f점   /   구슬 %d개", shop->info.distance, shop->info.rating,
                         marbleCount(shop)), 525, y+11, 21, 300, mint);
        const char *price = shop->price ? TextFormat("  /  %d원", shop->price) : "";
        label(TextFormat("%s  /  %s%s", shop->categoryText, shop->info.address, price), 360, y+42, 21, 620, soft);
    }
    if (!count) label(loaded < 0 ? "restaurants.tsv 파일을 열 수 없습니다" : "조건에 맞는 식당이 없습니다",
                      360, 517, 29, 650, WHITE);
}

static void menu(void) {
    static const char *notice = NULL;
    static double until;
    if (IsKeyPressed(KEY_R)) { resetOptions(&filter); page = 0; }
    if (IsKeyPressed(KEY_L)) reload();
    label("오늘은 뭐 먹지?", 192, 26, 42, 324, WHITE);
    label(filter.team.base_location, 409, 36, 22, 152, mint);
    if (button(498, 25, 190, "H   식사 이력", false, KEY_H)) { screen = HISTORY; return; }
    chooseFilters();
    drawCandidates();
    if (button(498, 820, 190, "조건 저장", false, 0)) {
        notice = saveOptions(&filter) ? "조건을 저장했습니다" : "저장 실패";
        until = GetTime() + 2;
    }
    const char *info = TextFormat("제외된 행 %d개   /   즐겨찾기는 구슬 1개 추가", skipped);
    if (filter.maxBudget >= 0) info = "가격 정보가 없는 식당은 예산 검색에서 제외됩니다";
    if (notice && GetTime() < until) info = notice;
    label(info, 360, 744, 20, 650, gold);
    label("R  조건 초기화       L  식당 파일 다시 읽기       ESC  종료", 360, 778, 20, 650, soft);
    playButtons();
}

// 5. 경기 화면 | 맵, 구슬, 결과와 식사 이력을 그립니다.
static void drawBoard(void) {
    DrawRectangleGradientV(0, 80, WIDTH, 727, (Color){19,31,76,255}, (Color){51,27,92,255});
    for (int i = 0; i < 95; i++) DrawCircle(17+i*139%686, 104+i*197%680, 1.5f, Fade(soft, 0.5f));
    for (int i = 0; i < COUNT(rails); i++) {
        Rail wall = rails[i];
        Color c = i < 11 ? (Color){129,106,252,255} : PINK;
        DrawLineEx(wall.a, wall.b, 2*RAIL_R, c);
        DrawCircleV(wall.a, RAIL_R, c);
        DrawCircleV(wall.b, RAIL_R, c);
        DrawLineEx(wall.a, wall.b, 3, Fade(WHITE, 0.48f));
    }
    for (int i = 0; i < pinCount; i++) {
        DrawCircleV(pins[i], PIN_R, soft);
        DrawCircle(pins[i].x-2, pins[i].y-2, 3, WHITE);
    }
    for (int i = 0; i < COUNT(bumpers); i++) {
        Vector2 p = bumpers[i].center;
        float r = bumpers[i].radius;
        Color c = i == 0 ? gold : mint;
        DrawCircleV(p, r+8, Fade(c, 0.16f));
        DrawCircleV(p, r, c);
        DrawCircleV(p, r-5, night);
        label("★", p.x, p.y-20, 36, 45, c);
    }
    for (int i = 0; i < 24; i++)
        DrawRectangle(300 + i%12*10, FINISH-10 + i/12*10, 10, 10, (i+i/12)%2 ? WHITE : night);
    for (int i = 0; i < ballCount; i++) {
        Ball b = balls[i];
        DrawCircleV(b.p, BALL_R+1, WHITE);
        DrawCircleV(b.p, BALL_R, b.color);
        DrawCircle(b.p.x-4, b.p.y-4, 3, WHITE);
    }
}

static void result(void) {
    Shop *win = &shops[winner];
    DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(night, 0.77f));
    DrawRectangleRounded((Rectangle){55,286,610,320}, 0.15f, 12, panel);
    label(weighted ? "★   가중치 추천   ★" : "★   오늘의 식당   ★", 360, 328, 28, 500, gold);
    label(win->info.name, 360, 389, 42, 568, WHITE);
    label(TextFormat("%s  /  %.0f m  /  %.1f점", win->categoryText, win->info.distance, win->info.rating),
          360, 460, 24, 555, soft);
    label(win->info.address, 360, 501, 23, 555, soft);
    const char *detail = weighted ? "최근 식사와 별점, 리뷰 수, 즐겨찾기 반영" : TextFormat("최단 기록   %.3f초", bestTime*DT);
    label(detail, 360, 550, 23, 550, mint);
    const char *save = record == SAVED ? "식사 기록 완료" : "E   이 식당에서 먹었어요";
    bool pressed = button(195, 646, 330, save, record != SAVED, KEY_E);
    if (pressed && record != SAVED) record = updateEatingHistory(win) ? SAVED : FAILED;
    if (record == FAILED) label("기록 실패   /   폴더 쓰기 권한을 확인하세요", 360, 710, 21, 620, gold);
    playButtons();
}

static void showHistory(void) {
    label("최근 식사 이력", 360, 39, 40, 620, WHITE);
    label("최신 10건의 음식 종류가 가중치 추천에 반영돼요", 360, 103, 22, 650, mint);
    if (!historyCount) label("결과 화면에서 E를 누르면 여기에 기록돼요", 360, 406, 26, 640, WHITE);
    for (int i = 0; i < historyCount; i++) {
        Meal *m = &history[i];
        int y = 162 + i*61;
        DrawRectangleRounded((Rectangle){32,y,656,53}, 0.35f, 8, panel);
        label(m->date, 155, y+14, 21, 226, soft);
        label(categoryName[m->category], 333, y+14, 22, 104, gold);
        label(m->name, 531, y+13, 23, 275, WHITE);
    }
    if (button(32, 820, 656, "R   목록으로", true, KEY_R) || IsKeyPressed(KEY_H)) screen = MENU;
}

static void race(void) {
    elapsed += fminf(GetFrameTime(), 0.05f);
    while (screen == RACING && elapsed >= DT) {
        step();
        elapsed -= DT;
    }
    drawBoard();
    if (screen == RESULT) result();
    else {
        for (int i = first; i < last; i++) {
            int j = i - first, x = 35 + j%2*350, y = 9 + j/2*33;
            DrawCircle(x, y+13, 10, colors[j]);
            label(shops[ids[i]].info.name, x+162, y, 24, 284, WHITE);
        }
        label(TextFormat("%d / %d 조   ·   구슬 %d개   ·   %.2f초",
                         group+1, groups, ballCount, tick*DT), 257, 831, 23, 445, mint);
    }
    if (button(498, 820, 190, "목록으로", false, KEY_R)) screen = MENU;
}

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(600, 750, "Star Drop | Team Restaurant Roulette");
    SetTargetFPS(60);
    srand((unsigned)time(NULL));
    loadOptions(&filter);
    loadHistory();
    makeMap();
    reload();

    while (!WindowShouldClose()) {
        float scale = fminf((float)GetScreenWidth()/WIDTH, (float)GetScreenHeight()/HEIGHT);
        if (scale <= 0) scale = 1;
        Camera2D cam = { .zoom = scale, .target = {WIDTH/2, HEIGHT/2},
                        .offset = {GetScreenWidth()/2.0f, GetScreenHeight()/2.0f} };
        mouse = GetScreenToWorld2D(GetMousePosition(), cam);
        click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        BeginDrawing();
        ClearBackground(night);
        BeginMode2D(cam);
        if (!font.texture.id) DrawText("Add korean.ttf and restart.", 98, 416, 30, WHITE);
        else if (screen == MENU) menu();
        else if (screen == HISTORY) showHistory();
        else race();
        EndMode2D();
        EndDrawing();
    }
    if (font.texture.id) UnloadFont(font);
    CloseWindow();
    return 0;
}
>>>>>>> 68f9bf785b4f013be3749730c5ecfe09cf8404b1
