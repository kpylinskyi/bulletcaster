//
// Created by Kyrylo Pylinskyi on 12/10/2026.
//

#ifndef BULLETCASTER_ALGUTIL_H
#define BULLETCASTER_ALGUTIL_H

#define ALGUTIL_SWAP(type, a, b) \
    do { \
        type tmp = (a); \
        (a) = (b); \
        (b) = tmp; \
    } while (0)

#define ALGUTIL_LESS(a, b) ((a) < (b))
#define ALGUTIL_GREATER(a, b) ((a) > (b))

#define ALGUTIL_INSERTION_SORT(type, array, element_count, compare) \
    do { \
        const int count = (element_count); \
        for (int i = 1; i < count; ++i) { \
            type key = (array)[i]; \
            int j = i - 1; \
            while (j >= 0) { \
                type previous = (array)[j]; \
                if (!(compare(key, previous))) break; \
                (array)[j + 1] = previous; \
                --j; \
            } \
            (array)[j + 1] = key; \
        } \
    } while (0)

#define ALGUTIL_REVERSE(type, array, count) \
    do { \
        int left = 0; \
        int right = (count) - 1; \
        while (left < right) { \
            ALGUTIL_SWAP(type, (array)[left], (array)[right]); \
            ++left; \
            --right; \
        } \
    } while (0)

#define ALGUTIL_INSERTION_SORT_BY_VALUE(index_type, value_type, indices, values, element_count, compare) \
    do { \
        const int count = (element_count); \
        for (int i = 1; i < count; ++i) { \
            index_type index = (indices)[i]; \
            value_type key = (values)[index]; \
            int j = i - 1; \
            while (j >= 0) { \
                value_type previous = (values)[(indices)[j]]; \
                if (!(compare(key, previous))) break; \
                (indices)[j + 1] = (indices)[j]; \
                --j; \
            } \
            (indices)[j + 1] = index; \
        } \
    } while (0)

#endif //BULLETCASTER_ALGUTIL_H
