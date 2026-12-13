
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <wininet.h>

#include "fetch.h"

#pragma comment(lib, "wininet.lib")

// 서원대학교 후문 기준 좌표
#define BASE_X "127.4823"
#define BASE_Y "36.6229"

// 검색 반경 3km
#define SEARCH_RADIUS 3000

// 카카오 API 페이지 설정
#define PAGE_SIZE 15
#define MAX_PAGES 3

#define RESPONSE_SIZE 65536

typedef struct {
    char* data;
    size_t size;
} ResponseBuffer;


// URL 인코딩
static char* encodeURL(const char* text) {

    const unsigned char* p = (const unsigned char*)text;

    size_t length = strlen(text);

    char* encoded = (char*)malloc(length * 3 + 1);

    if (encoded == NULL) {
        return NULL;
    }

    char* output = encoded;

    while (*p) {

        unsigned char c = *p++;

        if ((c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~') {

            *output++ = (char)c;
        }
        else {
            sprintf(output, "%%%02X", c);
            output += 3;
        }
    }

    *output = '\0';

    return encoded;
}


// 응답 데이터 추가
static int appendResponse(
    ResponseBuffer* buffer,
    const char* data,
    size_t length
) {

    char* newData = (char*)realloc(
        buffer->data,
        buffer->size + length + 1
    );

    if (newData == NULL) {
        return 0;
    }

    buffer->data = newData;

    memcpy(
        buffer->data + buffer->size,
        data,
        length
    );

    buffer->size += length;
    buffer->data[buffer->size] = '\0';

    return 1;
}


// JSON 문자열 추출
static int getJsonString(
    const char* start,
    const char* end,
    const char* key,
    char* output,
    size_t outputSize
) {

    char searchKey[100];

    snprintf(searchKey, sizeof(searchKey), "\"%s\"", key);

    const char* keyPos = strstr(start, searchKey);

    if (keyPos == NULL || keyPos >= end) {
        return 0;
    }

    const char* colon = strchr(keyPos, ':');

    if (colon == NULL || colon >= end) {
        return 0;
    }

    const char* value = colon + 1;

    while (value < end &&
        (*value == ' ' || *value == '\n' || *value == '\r')) {
        value++;
    }

    if (value >= end || *value != '"') {
        return 0;
    }

    value++;

    size_t index = 0;

    while (value < end && *value != '"' && index < outputSize - 1) {

        if (*value == '\\' && value + 1 < end) {

            value++;

            switch (*value) {
            case 'n':
                output[index++] = '\n';
                break;

            case 'r':
                output[index++] = '\r';
                break;

            case 't':
                output[index++] = '\t';
                break;

            default:
                output[index++] = *value;
                break;
            }
        }
        else {
            output[index++] = *value;
        }

        value++;
    }

    output[index] = '\0';

    return 1;
}


// 음식 카테고리 분류
// 돈까스는 일식으로 분류
static Category convertCategory(const char* categoryName) {

    if (strstr(categoryName, "돈까스") != NULL ||
        strstr(categoryName, "돈가스") != NULL) {
        return JAPANESE;
    }

    if (strstr(categoryName, "피자") != NULL) {
        return PIZZA;
    }

    if (strstr(categoryName, "치킨") != NULL) {
        return CHICKEN;
    }

    if (strstr(categoryName, "한식") != NULL) {
        return KOREAN;
    }

    if (strstr(categoryName, "중식") != NULL) {
        return CHINESE;
    }

    if (strstr(categoryName, "일식") != NULL) {
        return JAPANESE;
    }

    if (strstr(categoryName, "분식") != NULL) {
        return SNACK;
    }

    return ETC;
}


// 카카오 장소 URL로 중복 검사
static int isDuplicate(
    Restaurant restaurants[],
    int count,
    const char* placeUrl
) {

    if (placeUrl == NULL || placeUrl[0] == '\0') {
        return 0;
    }

    for (int i = 0; i < count; i++) {

        if (strcmp(
            restaurants[i].placeUrl,
            placeUrl
        ) == 0) {

            return 1;
        }
    }

    return 0;
}


// JSON에서 음식점 데이터 추출
static int parseRestaurants(
    const char* json,
    Restaurant restaurants[],
    int count,
    int maxCount
) {

    const char* documents = strstr(json, "\"documents\"");

    if (documents == NULL) {
        return count;
    }

    const char* pos = strchr(documents, '[');

    if (pos == NULL) {
        return count;
    }

    pos++;

    while (*pos != '\0' && *pos != ']' && count < maxCount) {

        if (*pos != '{') {
            pos++;
            continue;
        }

        const char* objectStart = pos;

        int depth = 0;
        int inString = 0;
        int escaped = 0;

        // JSON 객체 끝 위치 찾기
        while (*pos != '\0') {

            if (inString) {

                if (escaped) {
                    escaped = 0;
                }
                else if (*pos == '\\') {
                    escaped = 1;
                }
                else if (*pos == '"') {
                    inString = 0;
                }
            }
            else {

                if (*pos == '"') {
                    inString = 1;
                }
                else if (*pos == '{') {
                    depth++;
                }
                else if (*pos == '}') {

                    depth--;

                    if (depth == 0) {
                        break;
                    }
                }
            }

            pos++;
        }

        if (*pos == '\0') {
            break;
        }

        const char* objectEnd = pos;

        Restaurant r = { 0 };

        char categoryName[200] = "";
        char roadAddress[200] = "";
        char address[200] = "";
        char distanceText[30] = "";

        // 음식점 이름
        getJsonString(
            objectStart, objectEnd,
            "place_name",
            r.name, sizeof(r.name)
        );

        // 카테고리
        getJsonString(
            objectStart, objectEnd,
            "category_name",
            categoryName, sizeof(categoryName)
        );

        // 도로명 주소
        getJsonString(
            objectStart, objectEnd,
            "road_address_name",
            roadAddress, sizeof(roadAddress)
        );

        // 지번 주소
        getJsonString(
            objectStart, objectEnd,
            "address_name",
            address, sizeof(address)
        );

        if (roadAddress[0] != '\0') {
            strncpy(
                r.address,
                roadAddress,
                sizeof(r.address) - 1
            );
        }
        else {
            strncpy(
                r.address,
                address,
                sizeof(r.address) - 1
            );
        }

        // 카카오맵 URL
        getJsonString(
            objectStart, objectEnd,
            "place_url",
            r.placeUrl, sizeof(r.placeUrl)
        );

        // 거리
        getJsonString(
            objectStart, objectEnd,
            "distance",
            distanceText, sizeof(distanceText)
        );

        r.distance = atoi(distanceText);

        // 카테고리 변환
        r.category = convertCategory(categoryName);

        // 카카오 API 미제공 정보
        r.price = 0;
        r.rating = 0.0;
        r.reviewCount = 0;
        r.isFavorite = 0;

        // 이름이 있고 중복이 아닌 경우만 저장
        if (r.name[0] != '\0' &&
            !isDuplicate(restaurants, count, r.placeUrl)) {

            if (count < maxCount) {
                restaurants[count++] = r;
            }
        }

        pos++;
    }

    return count;
}


// 카카오 API 요청
static int requestKakaoAPI(
    const char* query,
    int page,
    Restaurant restaurants[],
    int count,
    int maxCount
) {

    const char* apiKey = getenv("KAKAO_REST_API_KEY");

    if (apiKey == NULL || apiKey[0] == '\0') {
        printf("카카오 REST API 키가 설정되지 않았습니다.\n");
        return count;
    }

    char* encodedQuery = encodeURL(query);

    if (encodedQuery == NULL) {
        return count;
    }

    char url[1000];

    snprintf(
        url,
        sizeof(url),
        "https://dapi.kakao.com/v2/local/search/keyword.json"
        "?query=%s&x=%s&y=%s&radius=%d"
        "&sort=distance&size=%d&page=%d",
        encodedQuery,
        BASE_X,
        BASE_Y,
        SEARCH_RADIUS,
        PAGE_SIZE,
        page
    );

    free(encodedQuery);

    char authHeader[500];

    snprintf(
        authHeader,
        sizeof(authHeader),
        "Authorization: KakaoAK %s\r\n",
        apiKey
    );

    HINTERNET internet = InternetOpenA(
        "RestaurantCollector",
        INTERNET_OPEN_TYPE_PRECONFIG,
        NULL,
        NULL,
        0
    );

    if (internet == NULL) {
        printf("인터넷 초기화 실패\n");
        return count;
    }

    HINTERNET request = InternetOpenUrlA(
        internet,
        url,
        authHeader,
        (DWORD)strlen(authHeader),
        INTERNET_FLAG_RELOAD | INTERNET_FLAG_SECURE,
        0
    );

    if (request == NULL) {
        printf("카카오 API 연결 실패: %s\n", query);
        InternetCloseHandle(internet);
        return count;
    }

    ResponseBuffer response = { NULL, 0 };

    char buffer[RESPONSE_SIZE];
    DWORD bytesRead = 0;

    int readSuccess = 1;

    // 응답 읽기
    while (InternetReadFile(
        request,
        buffer,
        sizeof(buffer),
        &bytesRead
    ) && bytesRead > 0) {

        if (!appendResponse(&response, buffer, bytesRead)) {
            printf("응답 메모리 할당 실패\n");
            readSuccess = 0;
            break;
        }
    }

    if (readSuccess && response.data != NULL) {

        count = parseRestaurants(
            response.data,
            restaurants,
            count,
            maxCount
        );
    }

    free(response.data);

    InternetCloseHandle(request);
    InternetCloseHandle(internet);

    return count;
}


// 음식점 데이터 수집
static int collectRestaurants(
    Restaurant restaurants[],
    int maxCount
) {

    const char* keywords[] = {
        "돈까스",
        "피자",
        "치킨",
        "한식",
        "중식",
        "일식",
        "분식"
    };

    int keywordCount = sizeof(keywords) / sizeof(keywords[0]);

    int count = 0;

    for (int i = 0; i < keywordCount && count < maxCount; i++) {

        printf("\n[%s] 음식점 검색\n", keywords[i]);

        for (int page = 1; page <= MAX_PAGES && count < maxCount; page++) {

            printf("페이지 %d 검색 중...\n", page);

            int beforeCount = count;

            count = requestKakaoAPI(
                keywords[i],
                page,
                restaurants,
                count,
                maxCount
            );

            printf("새로 추가된 음식점: %d개\n", count - beforeCount);
        }
    }

    return count;
}


// 데이터 수집 프로그램 시작점
int fetch_online_main(void) {

    Restaurant restaurants[MAX_RESTAURANTS] = { 0 };

    printf("====================================\n");
    printf(" 서원대학교 후문 음식점 데이터 수집\n");
    printf(" 검색 반경: 3km\n");
    printf(" 키워드: 7개\n");
    printf(" 키워드별 최대 검색: 45개\n");
    printf("====================================\n");

    int count = collectRestaurants(
        restaurants,
        MAX_RESTAURANTS
    );

    if (count == 0) {
        printf("\n수집된 음식점 정보가 없습니다.\n");
        return 1;
    }

    // TXT 파일 저장
    int savedCount = saveRestaurantsToFile(
        "restaurants.txt",
        restaurants,
        count
    );

    if (savedCount == 0) {
        printf("TXT 파일 저장에 실패했습니다.\n");
        return 1;
    }

    printf("\n====================================\n");
    printf("데이터 수집 및 저장 완료!\n");
    printf("중복 제거 후 음식점: %d개\n", savedCount);
    printf("저장 파일: restaurants.txt\n");
    printf("====================================\n");

    return 0;
}
