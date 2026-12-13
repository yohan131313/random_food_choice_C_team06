#ifdef _MSC_VER
#pragma warning(disable:4996)
#endif
#include "settings_filter.h"
#include <limits.h>
#include <errno.h>
#include <math.h>

static const char* CATEGORY_NAMES[MAX_CATEGORIES] = {
    "돈까스", "피자", "치킨", "한식", "중식", "일식", "분식"
};

// 1. 기본 설정값 초기화
void initDefaultSettings(FilterSettings* settings) {
    strcpy(settings->base_location, "학교 정문");
    settings->max_distance = 1000; // 기본 1km (1000m)
    for (int i = 0; i < MAX_CATEGORIES; i++) {
        settings->selected_cats[i] = 0; // 0으로 모두 미선택 -> 전체 허용 의미
    }
    settings->min_rating = 0.0;
}

// 2. 사용자 설정값 파일 저장 (텍스트 파일 입출력)
int saveSettings(const char* filename, const FilterSettings* settings) {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) {
        perror("설정 파일 저장 실패");
        return 0;
    }

    fprintf(fp, "LOCATION=%s\n", settings->base_location);
    fprintf(fp, "MAX_DISTANCE=%d\n", settings->max_distance);
    fprintf(fp, "MIN_RATING=%.1f\n", settings->min_rating);
    fprintf(fp, "CATEGORIES=%d %d %d %d %d %d %d\n",
            settings->selected_cats[0], settings->selected_cats[1],
            settings->selected_cats[2], settings->selected_cats[3],
            settings->selected_cats[4], settings->selected_cats[5],
            settings->selected_cats[6]);

    int ok = !ferror(fp);
    return fclose(fp) == 0 && ok;
}

// 3. 저장된 사용자 설정값 불러오기
// 파일에 항목이 빠져 있으면 기본값을 사용합니다. 너무 긴 위치 이름은 건너뜁니다.
int loadSettings(const char* filename, FilterSettings* settings) {
    initDefaultSettings(settings);
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) return 0;

    char line[512];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (!strchr(line, '\n') && !feof(fp)) {
            int c;
            do { c = fgetc(fp); } while (c != '\n' && c != EOF);
            continue;
        }
        char* key = line;
        if (strncmp(key, "\xEF\xBB\xBF", 3) == 0) key += 3;
        key[strcspn(key, "\r\n")] = '\0';
        char* value = strchr(key, '=');
        if (!value) continue;
        *value = '\0';
        value++;
        char* end;
        errno = 0;
        if (strcmp(key, "LOCATION") == 0) {
            if (*value && strlen(value) < sizeof settings->base_location)
                strcpy(settings->base_location, value);
        } else if (strcmp(key, "MAX_DISTANCE") == 0) {
            long meters = strtol(value, &end, 10);
            if (!errno && end != value && !*end && meters >= -1 && meters <= INT_MAX)
                settings->max_distance = (int)meters;
        } else if (strcmp(key, "MIN_RATING") == 0) {
            double rating = strtod(value, &end);
            if (!errno && end != value && !*end && isfinite(rating) && rating >= 0 && rating <= 5)
                settings->min_rating = rating;
        } else if (strcmp(key, "CATEGORIES") == 0) {
            char* flag = strtok(value, " \t");
            for (int i = 0; i < MAX_CATEGORIES && flag; i++) {
                settings->selected_cats[i] = strcmp(flag, "1") == 0;
                flag = strtok(NULL, " \t");
            }
        }
    }
    int ok = !ferror(fp);
    return fclose(fp) == 0 && ok;
}

// 4. 음식 종류 필터 판별 (미선택 시 전체 통과)
int isCategoryAllowed(const char* rest_category, const FilterSettings* settings) {
    int any_selected = 0;
    for (int i = 0; i < MAX_CATEGORIES; i++) {
        if (settings->selected_cats[i] == 1) {
            any_selected = 1;
            break;
        }
    }

    // 아무것도 선택하지 않았으면 전체 허용
    if (!any_selected) return 1;

    // 선택된 카테고리 중 식당의 분류 문자열이 포함되는지 확인
    for (int i = 0; i < MAX_CATEGORIES; i++) {
        if (settings->selected_cats[i] == 1) {
            if (strstr(rest_category, CATEGORY_NAMES[i]) != NULL) {
                return 1;
            }
        }
    }
    return 0;
}

// 5. 거리 + 음식 종류 + 별점 통합 필터링 함수 (핵심 로직)
int filterRestaurants(const Restaurant* src_list, int src_count,
                      Restaurant* dest_list, const FilterSettings* settings) {
    int filtered_count = 0;

    for (int i = 0; i < src_count; i++) {
        // (1) 거리 필터 검사 (-1은 '그외/전체' 옵션)
        if (settings->max_distance > 0 && src_list[i].distance > settings->max_distance) {
            continue;
        }

        // (2) 별점 필터 검사
        if (src_list[i].rating < settings->min_rating) {
            continue;
        }

        // (3) 음식 종류 필터 검사
        if (!isCategoryAllowed(src_list[i].category, settings)) {
            continue;
        }

        // 모든 조건 통과 시 결과 배열에 복사
        dest_list[filtered_count++] = src_list[i];
    }

    return filtered_count; // 필터링된 식당 수 반환
}

#ifdef SETTINGS_FILTER_TEST
// 단위 테스트용 main 함수 (팀 통합 시 main은 신재중 파트에서 호출)
int main(void) {
    FilterSettings my_settings;
    initDefaultSettings(&my_settings);

    // 사용자 설정 예시: 거리 1km(1000m), 돈까스(0)와 치킨(2) 선택, 최소 별점 4.0
    my_settings.max_distance = 1000;
    my_settings.selected_cats[CAT_DONKATSU] = 1;
    my_settings.selected_cats[CAT_CHICKEN] = 1;
    my_settings.min_rating = 4.0;

    // 파일 저장 및 불러오기 테스트
    saveSettings(SETTINGS_FILE, &my_settings);

    FilterSettings loaded_settings;
    loadSettings(SETTINGS_FILE, &loaded_settings);

    // 가상 식당 데이터 (남요한 API 파트가 넘겨줄 데이터 예시)
    Restaurant raw_list[4] = {
        {"정문왕돈까스", "충주시 대학로 12", "일식>돈까스", 350.0, 4.5, 1},
        {"멀리있는치킨", "충주시 호암동 88", "치킨,닭강정", 1400.0, 4.8, 0},
        {"별점낮은피자", "충주시 대학로 45", "양식>피자", 600.0, 3.2, 0},
        {"바삭한치킨집", "충주시 대학로 77", "치킨", 850.0, 4.3, 1}
    };

    Restaurant filtered_list[MAX_RESTAURANTS];
    int count = filterRestaurants(raw_list, 4, filtered_list, &loaded_settings);

    printf("=== [오늘은 뭐 먹징] 설정 기반 필터링 결과 (%d개) ===\n", count);
    printf("기준장소: %s | 최대거리: %dm | 최소별점: %.1f\n\n",
           loaded_settings.base_location, loaded_settings.max_distance, loaded_settings.min_rating);

    for (int i = 0; i < count; i++) {
        printf("%d. %s [%s] - 거리: %.0fm / 별점: %.1f\n",
               i + 1, filtered_list[i].name, filtered_list[i].category,
               filtered_list[i].distance, filtered_list[i].rating);
    }

    return 0;
}
#endif
