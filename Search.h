#pragma once

inline long long binarySearch(const Replay& replay, int frame,
    long long& comparisons) {
    long long left = 0;
    long long right = replay.keyFrameCount - 1;
    long long result = -1;
    comparisons = 0;

    while (left <= right) {
        long long middle = left + (right - left) / 2;
        ++comparisons;

        if (replay.keyFrames[middle].frame <= frame) {
            result = middle;
            left = middle + 1;
        }
        else {
            right = middle - 1;
        }
    }

    return result;
}

inline long long sequentialSearch(const Replay& replay, int frame,
    long long& comparisons) {
    long long result = -1;
    comparisons = 0;

    for (long long i = 0; i < replay.keyFrameCount; ++i) {
        ++comparisons;

        if (replay.keyFrames[i].frame > frame) {
            break;
        }

        result = i;
    }

    return result;
}