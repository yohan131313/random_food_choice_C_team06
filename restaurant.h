#ifndef RESTAURANT_H
#define RESTAURANT_H

#define MAX_RESTAURANTS 100
#define CATEGORY_COUNT 8

// 1. 음식 카테고리
typedef enum {
    KOREAN,
    CHINESE,
    JAPANESE,
    WESTERN,
    CHICKEN,
    PIZZA,
    SNACK,
    ETC
} Category;


// 2. 식당 정보 구조체
typedef struct {
    char name[100];

    Category category;

    int price;
    int distance;

    double rating;
    int reviewCount;

    int isFavorite;

} Restaurant;


// 3. 사용자 설정 구조체
typedef struct {
    int radius;
    int maxBudget;

    int selectedCategory;

    int favoriteOnly;

    int preferred[CATEGORY_COUNT];
    int disliked[CATEGORY_COUNT];

    int recentCount[CATEGORY_COUNT];

    int useRating;
    int useReview;

} UserSettings;


// 4. 함수 선언

// 식당 필터링
int filterRestaurants(
    Restaurant *r,
    UserSettings *user
);

// 최근 먹은 횟수에 따른 가중치
double getRecentPenalty(int count);

// 카테고리별 가중치
double getCategoryWeight(
    Category category,
    UserSettings *user
);

// 별점 및 리뷰 가중치
double getQualityWeight(
    Restaurant *r,
    UserSettings *user
);

// 가중치 기반 랜덤 선택
int weightedRandom(
    double weights[],
    int count
);

// 최종 식당 추천
int recommendRestaurant(
    Restaurant restaurants[],
    int count,
    UserSettings *user
);

// 식사 기록 업데이트
void updateEatingHistory(
    UserSettings *user,
    Category category
);

#endif