
#ifndef FETCH_H
#define FETCH_H

#include "restaurant.h"

// TXT 파일에 식당 정보를 저장하는 함수
// 성공하면 저장한 식당 개수 반환, 실패하면 0 반환
int saveRestaurantsToFile(
    const char* filename,
    Restaurant restaurants[],
    int count
);

// TXT 파일에서 식당 정보를 불러오는 함수
// 성공하면 불러온 식당 개수 반환, 실패하면 0 반환
int loadRestaurantsFromFile(
    const char* filename,
    Restaurant restaurants[],
    int maxCount
);

#endif
