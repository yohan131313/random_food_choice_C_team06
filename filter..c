int filterRestaurants(
    Restaurant *r,
    UserSettings *user
) {
    // 거리 검사
    if (r->distance > user->radius)
        return 0;

    // 가격 검사
    if (r->price > user->maxBudget)
        return 0;

    // 특정 카테고리 선택 검사
    if (user->selectedCategory != -1 &&
        r->category != user->selectedCategory)
        return 0;

    // 즐겨찾기만 추천
    if (user->favoriteOnly && !r->isFavorite)
        return 0;

    // 비선호 카테고리 제외
    if (user->disliked[r->category])
        return 0;

    return 1;
}