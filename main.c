int recommendRestaurant(
    Restaurant restaurants[],
    int count,
    UserSettings *user
) {
    int candidates[MAX_RESTAURANTS];
    int candidateCount = 0;

    // 1. 조건에 맞는 식당만 추출
    for (int i = 0; i < count; i++) {

        if (filterRestaurants(&restaurants[i], user)) {
            candidates[candidateCount++] = i;
        }
    }

    if (candidateCount == 0)
        return -1;

    // 2. 카테고리별 가중치 계산
    double categoryWeights[CATEGORY_COUNT] = {0};

    for (int i = 0; i < CATEGORY_COUNT; i++) {
        categoryWeights[i] =
            getCategoryWeight((Category)i, user);
    }

    // 3. 실제 후보가 존재하는 카테고리만 선택
    double availableWeights[MAX_RESTAURANTS];
    int availableCategories[MAX_RESTAURANTS];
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

    // 4. 카테고리 랜덤 선택
    int selected = weightedRandom(
        availableWeights,
        categoryCount
    );

    int selectedCategory =
        availableCategories[selected];

    // 5. 선택된 카테고리 안에서 식당 추출
    int finalCandidates[MAX_RESTAURANTS];
    double restaurantWeights[MAX_RESTAURANTS];
    int finalCount = 0;

    for (int i = 0; i < candidateCount; i++) {

        int index = candidates[i];

        if (restaurants[index].category == selectedCategory) {

            finalCandidates[finalCount] = index;

            // 즐겨찾기 가중치
            double weight = restaurants[index].isFavorite
                            ? 2.0 : 1.0;

            // 별점 및 리뷰 수 가중치
            weight *= getQualityWeight(
                &restaurants[index], user
            );

            restaurantWeights[finalCount] = weight;

            finalCount++;
        }
    }

    // 6. 최종 식당 선택
    int result = weightedRandom(
        restaurantWeights,
        finalCount
    );

    return finalCandidates[result];
}