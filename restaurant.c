
#include <stdlib.h>        // rand() 함수 사용을 위한 헤더
#include "restaurant.h"    // 구조체, 열거형, 함수 원형 사용


// 1. 식당 필터링 함수
// 사용자가 설정한 거리, 예산, 음식 종류 등을 기준으로 식당을 검사
int filterRestaurants(Restaurant *r, UserSettings *user) {

    // 잘못된 포인터가 전달되면 제외
    if (r == NULL || user == NULL)
        return 0;

    // 식당의 거리가 설정한 검색 범위를 초과하면 제외
    if (user->radius > 0 && r->distance > user->radius)
        return 0;

    // 식당 가격이 사용자의 최대 예산을 초과하면 제외
    // maxBudget이 0 이하라면 예산 제한을 적용하지 않음
    if (user->maxBudget > 0 && r->price > user->maxBudget)
        return 0;

    // 특정 음식 카테고리를 선택했다면 해당 카테고리만 허용
    // selectedCategory가 -1이면 전체 카테고리를 허용
    if (user->selectedCategory != -1 &&
        r->category != user->selectedCategory)
        return 0;

    // 즐겨찾기 전용 모드라면 즐겨찾기에 등록된 식당만 허용
    if (user->favoriteOnly && !r->isFavorite)
        return 0;

    // 모든 조건을 통과했다면 추천 후보로 사용
    return 1;
}


// 2. 최근 먹은 횟수에 따른 가중치 계산
// 같은 음식을 자주 먹었을수록 추천될 확률을 낮춤
double getRecentPenalty(int count) {

    // 최근 먹은 횟수가 0회라면 기본 가중치 적용
    if (count == 0) return 1.0;

    // 1회 먹었다면 가중치를 0.7배로 감소
    if (count == 1) return 0.7;

    // 2회 먹었다면 가중치를 0.5배로 감소
    if (count == 2) return 0.5;

    // 3회 먹었다면 가중치를 0.3배로 감소
    if (count == 3) return 0.3;

    // 4회 이상 먹었다면 가중치를 0.2배로 감소
    return 0.2;
}


// 3. 음식 카테고리별 가중치 계산
// 사용자의 선호도와 최근 식사 기록을 반영
double getCategoryWeight(Category category, UserSettings *user) {

    // 잘못된 카테고리나 포인터가 전달되면 기본 가중치 반환
    if (user == NULL || category < KOREAN || category >= CATEGORY_COUNT)
        return 1.0;

    // 모든 카테고리의 기본 가중치는 1.0
    double weight = 1.0;

    // 해당 카테고리를 선호한다면 추천 가중치를 2배로 증가
    if (user->preferred[category])
        weight *= 2.0;

    // 해당 카테고리를 비선호한다면 추천 가중치를 0.3배로 감소
    if (user->disliked[category])
        weight *= 0.3;

    // 최근 먹은 횟수에 따라 가중치를 추가로 감소
    weight *= getRecentPenalty(user->recentCount[category]);

    // 최종 계산된 카테고리 가중치 반환
    return weight;
}


// 4. 별점과 리뷰 수를 이용한 식당 품질 가중치 계산
double getQualityWeight(Restaurant *r, UserSettings *user) {

    // 잘못된 포인터가 전달되면 기본 가중치 반환
    if (r == NULL || user == NULL)
        return 1.0;

    // 기본 가중치는 1.0
    double weight = 1.0;

    // 사용자가 별점 반영을 선택했고 별점 정보가 있다면 별점을 가중치에 적용
    if (user->useRating && r->rating > 0)
        weight *= 1.0 + r->rating / 10.0;

    // 사용자가 리뷰 수 반영을 선택했고 리뷰 정보가 있다면 리뷰 수를 가중치에 적용
    if (user->useReview && r->reviewCount > 0) {

        int reviews = r->reviewCount;

        // 리뷰 수가 1000개를 넘더라도 최대 1000개까지만 반영
        // 리뷰 수가 지나치게 많아 추천 확률이 커지는 것을 방지
        if (reviews > 1000)
            reviews = 1000;

        // 리뷰 수를 이용하여 가중치를 계산
        weight *= 1.0 + reviews / 5000.0;
    }

    // 최종 품질 가중치 반환
    return weight;
}


// 5. 가중치 기반 무작위 선택 함수
// 가중치가 높은 항목일수록 선택될 확률이 높아짐
int weightedRandom(double weights[], int count) {

    // 잘못된 배열이나 개수가 전달되면 -1 반환
    if (weights == NULL || count <= 0)
        return -1;

    // 모든 항목의 가중치를 더할 변수
    double totalWeight = 0;

    // 전체 가중치 합계 계산
    for (int i = 0; i < count; i++) {
        if (weights[i] > 0)
            totalWeight += weights[i];
    }

    // 전체 가중치가 0 이하라면 선택할 수 없으므로 -1 반환
    if (totalWeight <= 0)
        return -1;

    // 0부터 전체 가중치 합계 사이의 무작위 숫자 생성
    double randomValue =
        ((double)rand() / ((double)RAND_MAX + 1.0)) * totalWeight;

    // 무작위 숫자에서 각 항목의 가중치를 차례대로 뺌
    for (int i = 0; i < count; i++) {

        if (weights[i] <= 0)
            continue;

        randomValue -= weights[i];

        // 0보다 작아지는 순간 해당 항목을 선택
        if (randomValue < 0)
            return i;
    }

    // 부동소수점 계산 및 난수 경계 상황을 대비한 마지막 유효 인덱스 반환
    for (int i = count - 1; i >= 0; i--) {
        if (weights[i] > 0)
            return i;
    }

    return -1;
}


// 6. 최종 식당 추천 함수
int recommendRestaurant(Restaurant restaurants[], int count,
                        UserSettings *user) {

    // 잘못된 배열이나 사용자 설정이 전달되면 -1 반환
    if (restaurants == NULL || user == NULL || count <= 0)
        return -1;

    // 식당 데이터가 저장 가능한 최대 개수를 초과하지 않도록 제한
    if (count > MAX_RESTAURANTS)
        count = MAX_RESTAURANTS;

    // 필터링을 통과한 식당의 원래 배열 인덱스를 저장
    int candidates[MAX_RESTAURANTS];

    // 추천 후보 식당의 개수
    int candidateCount = 0;


    // 1단계: 사용자 조건에 맞는 식당 필터링
    for (int i = 0; i < count; i++) {

        // 조건에 맞는 식당만 후보 배열에 추가
        if (filterRestaurants(&restaurants[i], user)) {
            candidates[candidateCount++] = i;
        }
    }

    // 조건에 맞는 식당이 하나도 없다면 -1 반환
    if (candidateCount == 0)
        return -1;


    // 2단계: 음식 카테고리별 가중치 계산
    double categoryWeights[CATEGORY_COUNT] = { 0 };

    for (int i = 0; i < CATEGORY_COUNT; i++) {

        // 각 카테고리의 선호도와 최근 식사 기록을 반영
        categoryWeights[i] =
            getCategoryWeight((Category)i, user);
    }


    // 실제 후보 식당이 존재하는 카테고리만 따로 저장
    double availableWeights[CATEGORY_COUNT];
    int availableCategories[CATEGORY_COUNT];

    // 추천 가능한 카테고리의 개수
    int categoryCount = 0;


    // 3단계: 후보 식당이 존재하는 카테고리 찾기
    for (int c = 0; c < CATEGORY_COUNT; c++) {

        int exists = 0;

        // 후보 식당들을 확인하여 해당 카테고리가 존재하는지 검사
        for (int i = 0; i < candidateCount; i++) {

            if (restaurants[candidates[i]].category == c) {
                exists = 1;
                break;
            }
        }

        // 해당 카테고리에 식당이 있다면 추천 가능한 카테고리로 등록
        if (exists) {

            availableCategories[categoryCount] = c;

            availableWeights[categoryCount] = categoryWeights[c];

            categoryCount++;
        }
    }


    // 4단계: 가중치에 따라 음식 카테고리 하나 선택
    int selected = weightedRandom(availableWeights, categoryCount);

    // 카테고리 선택에 실패했다면 -1 반환
    if (selected == -1)
        return -1;

    // 선택된 카테고리 번호 저장
    int selectedCategory = availableCategories[selected];


    // 5단계: 선택된 카테고리에 속한 식당만 추출
    int finalCandidates[MAX_RESTAURANTS];

    // 각 식당의 추천 가중치를 저장할 배열
    double restaurantWeights[MAX_RESTAURANTS];

    // 최종 식당 후보의 개수
    int finalCount = 0;


    for (int i = 0; i < candidateCount; i++) {

        // 후보 배열에 저장된 실제 식당 배열의 인덱스
        int index = candidates[i];

        // 선택된 카테고리와 동일한 식당만 처리
        if (restaurants[index].category == selectedCategory) {

            finalCandidates[finalCount] = index;

            // 즐겨찾기 식당이면 기본 가중치를 2배로 증가
            double weight = restaurants[index].isFavorite ? 2.0 : 1.0;

            // 별점과 리뷰 수를 반영하여 추가 가중치 계산
            weight *= getQualityWeight(&restaurants[index], user);

            // 계산된 가중치를 배열에 저장
            restaurantWeights[finalCount] = weight;

            // 최종 후보 개수 증가
            finalCount++;
        }
    }


    // 6단계: 선택된 카테고리 안에서 식당 하나를 무작위 선택
    int result = weightedRandom(restaurantWeights, finalCount);

    // 식당 선택에 실패했다면 -1 반환
    if (result == -1)
        return -1;

    // 최종 선택된 식당의 원래 배열 인덱스 반환
    return finalCandidates[result];
}


// 7. 식사 완료 후 기록 업데이트
// 실제로 식사를 마쳤을 때 해당 카테고리의 먹은 횟수를 증가
void updateEatingHistory(UserSettings *user, Category category) {

    // 잘못된 포인터나 카테고리가 전달되면 기록하지 않음
    if (user == NULL || category < KOREAN || category >= CATEGORY_COUNT)
        return;

    // 해당 음식 카테고리의 최근 식사 횟수를 1 증가
    user->recentCount[category]++;
}
