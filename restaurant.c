#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "restaurant.h"


// 1. 식당 필터링
// 거리, 가격, 카테고리, 즐겨찾기 조건 검사
int filterRestaurants(Restaurant *r, UserSettings *user) {

    if (r->distance > user->radius)
        return 0;

    if (r->price > user->maxBudget)
        return 0;

    if (user->selectedCategory != -1 &&
        r->category != user->selectedCategory)
        return 0;

    if (user->favoriteOnly && !r->isFavorite)
        return 0;

    // 비선호 음식은 제외하지 않고 확률만 감소시킴

    return 1;
}


// 2. 최근 먹은 횟수에 따른 가중치
double getRecentPenalty(int count) {

    if (count == 0) return 1.0;
    if (count == 1) return 0.7;
    if (count == 2) return 0.5;
    if (count == 3) return 0.3;

    return 0.2;
}


// 3. 카테고리별 가중치 계산
double getCategoryWeight(
    Category category,
    UserSettings *user
) {
    double weight = 1.0;

    // 선호 음식
    if (user->preferred[category])
        weight *= 2.0;

    // 비선호 음식
    if (user->disliked[category])
        weight *= 0.3;

    // 최근 먹은 횟수
    weight *= getRecentPenalty(
        user->recentCount[category]
    );

    return weight;
}


// 4. 별점 및 리뷰 수 가중치
double getQualityWeight(
    Restaurant *r,
    UserSettings *user
) {
    double weight = 1.0;

    // 별점 반영
    if (user->useRating)
        weight *= 1.0 + r->rating / 10.0;

    // 리뷰 수 반영
    if (user->useReview) {
        int reviews = r->reviewCount;

        if (reviews > 1000)
            reviews = 1000;

        weight *= 1.0 + reviews / 5000.0;
    }

    return weight;
}


// 5. 가중치 기반 랜덤 선택
int weightedRandom(double weights[], int count) {

    double totalWeight = 0;

    for (int i = 0; i < count; i++)
        totalWeight += weights[i];

    if (totalWeight <= 0)
        return -1;

    double randomValue =
        ((double)rand() / RAND_MAX) * totalWeight;

    for (int i = 0; i < count; i++) {

        randomValue -= weights[i];

        if (randomValue < 0)
            return i;
    }

    return count - 1;
}


// 6. 최종 식당 추천
int recommendRestaurant(
    Restaurant restaurants[],
    int count,
    UserSettings *user
) {
    int candidates[MAX_RESTAURANTS];
    int candidateCount = 0;

    // 조건에 맞는 식당 추출
    for (int i = 0; i < count; i++) {

        if (filterRestaurants(&restaurants[i], user)) {
            candidates[candidateCount++] = i;
        }
    }

    if (candidateCount == 0)
        return -1;


    // 카테고리별 가중치 계산
    double categoryWeights[CATEGORY_COUNT] = {0};

    for (int i = 0; i < CATEGORY_COUNT; i++) {
        categoryWeights[i] =
            getCategoryWeight((Category)i, user);
    }


    // 실제 식당이 존재하는 카테고리만 추출
    double availableWeights[CATEGORY_COUNT];
    int availableCategories[CATEGORY_COUNT];
    int categoryCount = 0;

    for (int c = 0; c < CATEGORY_COUNT; c++) {

        int exists = 0;

        for (int i = 0; i < candidateCount; i++) {

            if (restaurants[candidates[i]].category == c) {
                exists = 1;
                break;
            }
        }

        if (exists) {
            availableCategories[categoryCount] = c;
            availableWeights[categoryCount] =
                categoryWeights[c];

            categoryCount++;
        }
    }


    // 카테고리 랜덤 선택
    int selected = weightedRandom(
        availableWeights,
        categoryCount
    );

    if (selected == -1)
        return -1;

    int selectedCategory =
        availableCategories[selected];


    // 선택된 카테고리 내 식당 추출
    int finalCandidates[MAX_RESTAURANTS];
    double restaurantWeights[MAX_RESTAURANTS];
    int finalCount = 0;

    for (int i = 0; i < candidateCount; i++) {

        int index = candidates[i];

        if (restaurants[index].category == selectedCategory) {

            finalCandidates[finalCount] = index;

            // 즐겨찾기 가중치
            double weight =
                restaurants[index].isFavorite ? 2.0 : 1.0;

            // 별점 및 리뷰 수 가중치
            weight *= getQualityWeight(
                &restaurants[index], user
            );

            restaurantWeights[finalCount] = weight;

            finalCount++;
        }
    }


    // 최종 식당 랜덤 선택
    int result = weightedRandom(
        restaurantWeights,
        finalCount
    );

    if (result == -1)
        return -1;

    return finalCandidates[result];
}


// 7. 식사 완료 후 기록 업데이트
void updateEatingHistory(
    UserSettings *user,
    Category category
) {
    user->recentCount[category]++;
}