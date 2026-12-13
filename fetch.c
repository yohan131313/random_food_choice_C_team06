
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fetch.h"

// 문자열을 목적지 배열에 안전하게 복사하는 함수
static void copyText(char* dest, size_t destSize, const char* src) {
    if (dest == NULL || destSize == 0) {
        return;
    }

    if (src == NULL) {
        dest[0] = '\0';
        return;
    }

    strncpy(dest, src, destSize - 1);
    dest[destSize - 1] = '\0';
}


// TXT 한 줄을 탭 기준으로 나누는 함수
static int splitLine(char* line, char* fields[], int fieldCount) {
    int count = 0;

    fields[count++] = line;

    for (char* p = line; *p != '\0'; p++) {
        if (*p == '\t') {
            *p = '\0';

            if (count < fieldCount) {
                fields[count++] = p + 1;
            }
        }

        if (*p == '\n' || *p == '\r') {
            *p = '\0';
        }
    }

    return count;
}


// 1. TXT 파일에 식당 정보를 저장하는 함수
int saveRestaurantsToFile(
    const char* filename,
    Restaurant restaurants[],
    int count
) {
    if (filename == NULL || restaurants == NULL || count <= 0) {
        return 0;
    }

    FILE* fp = fopen(filename, "w");

    if (fp == NULL) {
        printf("식당 데이터 파일을 저장할 수 없습니다.\n");
        return 0;
    }

    // 첫 번째 줄은 데이터 항목 이름
    fprintf(
        fp,
        "name\tcategory\tprice\tdistance\trating\treviewCount"
        "\tisFavorite\taddress\tplaceUrl\n"
    );

    int savedCount = 0;

    for (int i = 0; i < count; i++) {

        // 탭이나 줄바꿈이 포함된 문자열은 저장하지 않도록 검사
        if (strchr(restaurants[i].name, '\t') != NULL ||
            strchr(restaurants[i].name, '\n') != NULL ||
            strchr(restaurants[i].address, '\t') != NULL ||
            strchr(restaurants[i].address, '\n') != NULL ||
            strchr(restaurants[i].placeUrl, '\t') != NULL ||
            strchr(restaurants[i].placeUrl, '\n') != NULL) {
            continue;
        }

        fprintf(
            fp,
            "%s\t%d\t%d\t%d\t%.2f\t%d\t%d\t%s\t%s\n",
            restaurants[i].name,
            (int)restaurants[i].category,
            restaurants[i].price,
            restaurants[i].distance,
            restaurants[i].rating,
            restaurants[i].reviewCount,
            restaurants[i].isFavorite,
            restaurants[i].address,
            restaurants[i].placeUrl
        );

        savedCount++;
    }

    fclose(fp);

    printf("%d개의 식당 정보를 저장했습니다.\n", savedCount);

    return savedCount;
}


// 2. TXT 파일에서 식당 정보를 불러오는 함수
int loadRestaurantsFromFile(
    const char* filename,
    Restaurant restaurants[],
    int maxCount
) {
    if (filename == NULL || restaurants == NULL || maxCount <= 0) {
        return 0;
    }

    if (maxCount > MAX_RESTAURANTS) {
        maxCount = MAX_RESTAURANTS;
    }

    FILE* fp = fopen(filename, "r");

    if (fp == NULL) {
        printf("식당 데이터 파일을 찾을 수 없습니다: %s\n", filename);
        return 0;
    }

    char line[1000];
    int loadedCount = 0;

    // 첫 번째 줄은 항목 이름이므로 건너뛰기
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL &&
           loadedCount < maxCount) {

        char* fields[9];

        int fieldCount = splitLine(line, fields, 9);

        if (fieldCount != 9) {
            continue;
        }

        Restaurant r = { 0 };

        // 식당 이름
        copyText(r.name, sizeof(r.name), fields[0]);

        // 음식 카테고리
        r.category = (Category)atoi(fields[1]);

        // 가격
        r.price = atoi(fields[2]);

        // 거리
        r.distance = atoi(fields[3]);

        // 별점
        r.rating = atof(fields[4]);

        // 리뷰 개수
        r.reviewCount = atoi(fields[5]);

        // 즐겨찾기 여부
        r.isFavorite = atoi(fields[6]);

        // 주소
        copyText(r.address, sizeof(r.address), fields[7]);

        // 카카오맵 상세 페이지 링크
        copyText(r.placeUrl, sizeof(r.placeUrl), fields[8]);

        if (r.name[0] == '\0') {
            continue;
        }

        // 구조체 배열에 저장
        restaurants[loadedCount] = r;

        loadedCount++;
    }

    fclose(fp);

    printf("%d개의 식당 정보를 불러왔습니다.\n", loadedCount);

    return loadedCount;
}
