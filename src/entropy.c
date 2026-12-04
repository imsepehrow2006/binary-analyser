#include <math.h>
#include "entropy.h"

double calc_entropy(const unsigned char *data, long size)

{
    if (size <= 0)
    {
        return 0.0;
    }

    long counts[256] = {0};

    for (long i = 0; i < size; i++)
    {
        counts[data[i]]++;
    }
    double result = 0.0;

    for (int j = 0; j < 256; j++)
    {
        if (counts[j] == 0)
        {
            continue;
        }

        double p = (double)counts[j] / size;
        result -= p * log2(p);
    }

    return result;
}