int weightedRandom(double weights[], int count) {

    double totalWeight = 0;

    // 전체 가중치 합산
    for (int i = 0; i < count; i++) {
        totalWeight += weights[i];
    }

    if (totalWeight <= 0)
        return -1;

    // 0 ~ 전체 가중치 사이의 난수
    double randomValue =
        ((double)rand() / RAND_MAX) * totalWeight;

    // 가중치 구간에서 선택
    for (int i = 0; i < count; i++) {

        randomValue -= weights[i];

        if (randomValue < 0)
            return i;
    }

    return count - 1;
}