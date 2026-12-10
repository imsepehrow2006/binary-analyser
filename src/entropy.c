#include <math.h>
#include "entropy.h"


/*
How unpredictable the bytes are from 0 to 8
text scores 4-5, compiled code 6ish compressed or encrypted 7.9+
so a section above ~7.5 is probably packed
*/
double calc_entropy(const unsigned char *data, long size)

{
    if (size <= 0)
    {
        return 0.0;
    }

    // one counter pre possible bytes value - a byte can only be 0-255
    long counts[256] = {0};

    for (long i = 0; i < size; i++)
    {
        counts[data[i]]++;
    }
    double result = 0.0;

    for (int j = 0; j < 256; j++)
    {
        // log(0) is -infinity so zero counts have to be skipped
        if (counts[j] == 0)
        {
            continue;
        }

        double p = (double)counts[j] / size;
        // log2 of anything under 1 is negative, so subtracting makes the total positive
        result -= p * log2(p);
    }

    return result;
}