double getQualityWeight(
    Restaurant *r,
    UserSettings *user
) {
    double weight = 1.0;

    // 별점 반영 (최대 약 1.5배)
    if (user->useRating) {
        weight *= 1.0 + r->rating / 10.0;
    }

    // 리뷰 수 반영 (최대 1.2배)
    if (user->useReview) {
        int reviews = r->reviewCount;

        if (reviews > 1000)
            reviews = 1000;

        weight *= 1.0 + reviews / 5000.0;
    }

    return weight;
}