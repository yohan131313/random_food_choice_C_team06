double getCategoryWeight(
    Category category,
    UserSettings *user
) {
    double weight = 1.0;

    // 선호 카테고리
    if (user->preferred[category])
        weight *= 2.0;

    // 비선호 카테고리
    if (user->disliked[category])
        weight *= 0.3;

    // 최근 먹은 횟수
    weight *= getRecentPenalty(
        user->recentCount[category]
    );

    return weight;
}