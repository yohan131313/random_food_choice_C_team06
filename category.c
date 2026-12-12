#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_RESTAURANTS 100
#define CATEGORY_COUNT 8

// 음식 카테고리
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

// 식당 정보
typedef struct {
    char name[100];
    Category category;

    int price;
    int distance;

    double rating;
    int reviewCount;

    int isFavorite;
} Restaurant;

// 사용자 설정
typedef struct {
    int radius;             // 검색 반경
    int maxBudget;          // 최대 예산

    int selectedCategory;   // -1이면 전체

    int favoriteOnly;       // 즐겨찾기만 추천

    int preferred[CATEGORY_COUNT];
    int disliked[CATEGORY_COUNT];

    int recentCount[CATEGORY_COUNT];

    int useRating;          // 별점 반영
    int useReview;          // 리뷰 수 반영
} UserSettings;