
#ifndef RESTAURANT_H
#define RESTAURANT_H

// 식당 데이터를 최대 350개까지 저장할 수 있도록 제한
#define MAX_RESTAURANTS 350

// 음식 카테고리의 종류를 8개로 지정
#define CATEGORY_COUNT 8


// 음식 카테고리를 구분하기 위한 열거형(enum)
// 각 항목은 자동으로 0부터 번호가 부여됨
typedef enum {
    KOREAN = 0,  // 한식
    CHINESE,     // 중식
    JAPANESE,    // 일식 (돈까스 포함)
    WESTERN,     // 양식
    CHICKEN,     // 치킨
    PIZZA,       // 피자
    SNACK,       // 분식
    ETC          // 기타
} Category;


// 식당 한 곳의 정보를 저장하는 구조체
typedef struct {
    char name[100];       // 식당 이름
    char address[200];    // 식당 주소
    char placeUrl[300];   // 카카오맵 상세 페이지 링크

    Category category;    // 식당의 음식 카테고리
    int price;            // 식당의 예상 가격
    int distance;         // 사용자로부터 식당까지의 거리(m)
    double rating;        // 식당의 별점
    int reviewCount;      // 식당의 리뷰 개수
    int isFavorite;       // 즐겨찾기 여부 (1: 등록, 0: 미등록)
} Restaurant;


// 사용자가 설정한 추천 조건을 저장하는 구조체
typedef struct {
    int radius;                       // 검색할 최대 거리
    int maxBudget;                    // 사용자가 설정한 최대 예산
    int selectedCategory;             // 선택한 음식 카테고리 (-1이면 전체)

    int favoriteOnly;                 // 즐겨찾기 식당만 추천할지 여부

    int preferred[CATEGORY_COUNT];   // 선호하는 음식 카테고리
                                      // 1: 선호, 0: 일반

    int disliked[CATEGORY_COUNT];    // 비선호하는 음식 카테고리
                                      // 1: 비선호, 0: 일반

    int recentCount[CATEGORY_COUNT]; // 최근 먹은 카테고리별 횟수

    int useRating;                    // 별점을 추천에 반영할지 여부
    int useReview;                    // 리뷰 수를 추천에 반영할지 여부
} UserSettings;


// 식당이 사용자의 검색 조건에 맞는지 검사하는 함수
// 반환값: 1이면 조건에 맞음, 0이면 조건에 맞지 않음
int filterRestaurants(Restaurant *r, UserSettings *user);


// 최근 먹은 횟수에 따라 추천 가중치를 계산하는 함수
// 많이 먹은 음식일수록 가중치가 낮아짐
double getRecentPenalty(int count);


// 음식 카테고리의 선호도와 최근 식사 기록을 반영해 가중치를 계산하는 함수
double getCategoryWeight(Category category, UserSettings *user);


// 식당의 별점과 리뷰 수를 바탕으로 가중치를 계산하는 함수
double getQualityWeight(Restaurant *r, UserSettings *user);


// 가중치에 비례하여 무작위로 하나를 선택하는 함수
int weightedRandom(double weights[], int count);


// 사용자 설정과 식당 정보를 바탕으로 최종 식당을 추천하는 함수
// 반환값: 추천된 식당의 배열 인덱스, 추천할 식당이 없으면 -1
int recommendRestaurant(
    Restaurant restaurants[],
    int count,
    UserSettings *user
);


// 사용자가 실제로 식사를 완료했을 때 음식 카테고리의 식사 기록을 증가시키는 함수
void updateEatingHistory(UserSettings *user, Category category);


#endif
