
#pragma warning(disable:4996)
#include "settings_filter.h"

static const char* CATEGORY_NAMES[MAX_CATEGORIES] = {
    "돈까스", "피자", "치킨", "한식", "중식", "일식", "분식"
};

// FoodCategory와 Category를 연결하기 위한 변환 함수
static Category convertCategory(FoodCategory category) {
    switch (category) {
    case CAT_DONKATSU: return JAPANESE;
    case CAT_PIZZA:    return PIZZA;
    case CAT_CHICKEN:  return CHICKEN;
    case CAT_KOREAN:   return KOREAN;
    case CAT_CHINESE:  return CHINESE;
    case CAT_JAPANESE: return JAPANESE;
    case CAT_SNACK:    return SNACK;
    default:           return ETC;
    }
}


// 1. 기본 설정값 초기화
void initDefaultSettings(FilterSettings* settings) {
    if (settings == NULL) return;

    strcpy(settings->base_location, "학교 정문");
    settings->max_distance = 1000; // 기본 1km (1000m)

    for (int i = 0; i < MAX_CATEGORIES; i++) {
        settings->selected_cats[i] = 0; // 0으로 모두 미선택 -> 전체 허용 의미
    }

    settings->min_rating = 0.0;
}


// 2. 사용자 설정값 파일 저장 (텍스트 파일 입출력)
int saveSettings(const char* filename, const FilterSettings* settings) {
    if (filename == NULL || settings == NULL) return 0;

    FILE* fp = fopen(filename, "w");

    if (fp == NULL) {
        perror("설정 파일 저장 실패");
        return 0;
    }

    fprintf(fp, "LOCATION=%s\n", settings->base_location);
    fprintf(fp, "MAX_DISTANCE=%d\n", settings->max_distance);
    fprintf(fp, "MIN_RATING=%.1f\n", settings->min_rating);

    fprintf(fp, "CATEGORIES=%d %d %d %d %d %d %d\n",
        settings->selected_cats[0],
        settings->selected_cats[1],
        settings->selected_cats[2],
        settings->selected_cats[3],
        settings->selected_cats[4],
        settings->selected_cats[5],
        settings->selected_cats[6]);

    fclose(fp);
    return 1;
}


// 3. 저장된 사용자 설정값 불러오기
int loadSettings(const char* filename, FilterSettings* settings) {
    if (filename == NULL || settings == NULL) return 0;

    FILE* fp = fopen(filename, "r");

    if (fp == NULL) {
        // 기존 설정 파일이 없으면 기본값으로 초기화
        initDefaultSettings(settings);
        return 0;
    }

    char line[256];

    while (fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0'; // 개행 문자 제거

        if (strncmp(line, "LOCATION=", 9) == 0) {
            strncpy(settings->base_location, line + 9,
                sizeof(settings->base_location) - 1);
            settings->base_location[sizeof(settings->base_location) - 1] = '\0';
        }
        else if (strncmp(line, "MAX_DISTANCE=", 13) == 0) {
            settings->max_distance = atoi(line + 13);
        }
        else if (strncmp(line, "MIN_RATING=", 11) == 0) {
            settings->min_rating = atof(line + 11);
        }
        else if (strncmp(line, "CATEGORIES=", 11) == 0) {
            sscanf(line + 11, "%d %d %d %d %d %d %d",
                &settings->selected_cats[0],
                &settings->selected_cats[1],
                &settings->selected_cats[2],
                &settings->selected_cats[3],
                &settings->selected_cats[4],
                &settings->selected_cats[5],
                &settings->selected_cats[6]);
        }
    }

    fclose(fp);
    return 1;
}


// 4. 음식 종류 필터 판별 (미선택 시 전체 통과)
int isCategoryAllowed(Category rest_category, const FilterSettings* settings) {
    int any_selected = 0;

    for (int i = 0; i < MAX_CATEGORIES; i++) {
        if (settings->selected_cats[i] == 1) {
            any_selected = 1;
            break;
        }
    }

    // 아무것도 선택하지 않았으면 전체 허용
    if (!any_selected) return 1;

    // 선택된 카테고리 중 식당의 분류가 일치하는지 확인
    for (int i = 0; i < MAX_CATEGORIES; i++) {
        if (settings->selected_cats[i] == 1) {
            if (convertCategory((FoodCategory)i) == rest_category) {
                return 1;
            }
        }
    }

    return 0;
}


// 5. 거리 + 음식 종류 + 별점 통합 필터링 함수 (핵심 로직)
int filterBySettings(const Restaurant* src_list, int src_count,
    Restaurant* dest_list, const FilterSettings* settings) {

    if (src_list == NULL || dest_list == NULL || settings == NULL) {
        return 0;
    }

    int filtered_count = 0;

    for (int i = 0; i < src_count; i++) {

        // (1) 거리 필터 검사 (-1은 '그외/전체' 옵션)
        if (settings->max_distance > 0 &&
            src_list[i].distance > settings->max_distance) {
            continue;
        }

        // (2) 별점 필터 검사
        // 별점이 0이면 정보가 없는 것이므로 제외하지 않음
        if (src_list[i].rating > 0 &&
            src_list[i].rating < settings->min_rating) {
            continue;
        }

        // (3) 음식 종류 필터 검사
        if (!isCategoryAllowed(src_list[i].category, settings)) {
            continue;
        }

        // 모든 조건 통과 시 결과 배열에 복사
        if (filtered_count < MAX_RESTAURANTS) {
            dest_list[filtered_count++] = src_list[i];
        }
    }

    return filtered_count; // 필터링된 식당 수 반환
}
