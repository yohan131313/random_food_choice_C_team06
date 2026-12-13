
#ifndef SETTINGS_FILTER_H
#define SETTINGS_FILTER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "restaurant.h"

#define MAX_CATEGORIES 7
#define SETTINGS_FILE "user_settings.txt"

// 음식 종류 열거형 (미선택 시 전체)
typedef enum {
    CAT_DONKATSU = 0, // 돈까스
    CAT_PIZZA,        // 피자
    CAT_CHICKEN,      // 치킨
    CAT_KOREAN,       // 한식
    CAT_CHINESE,      // 중식
    CAT_JAPANESE,     // 일식
    CAT_SNACK         // 분식
} FoodCategory;


// 정혜승 담당: 사용자 설정값 구조체
typedef struct {
    char base_location[100];           // 기준 장소 (예: 학교 정문)
    int max_distance;                  // 허용 최대 거리 (500, 1000, 1500, -1: 전체)
    int selected_cats[MAX_CATEGORIES]; // 선택된 음식 종류 (1: 선택, 0: 미선택)
    double min_rating;                 // 최소 허용 별점 (0.0 ~ 5.0)
} FilterSettings;


// 함수 원형 선언

void initDefaultSettings(FilterSettings* settings);
int saveSettings(const char* filename, const FilterSettings* settings);
int loadSettings(const char* filename, FilterSettings* settings);
int isCategoryAllowed(Category rest_category, const FilterSettings* settings);
int filterBySettings(const Restaurant* src_list, int src_count,
                     Restaurant* dest_list, const FilterSettings* settings);

#endif
