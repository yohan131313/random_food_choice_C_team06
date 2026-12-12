double getRecentPenalty(int count) {

    if (count == 0)
        return 1.0;

    if (count == 1)
        return 0.7;

    if (count == 2)
        return 0.5;

    if (count == 3)
        return 0.3;

    return 0.2;
}