#include "ui/widget/bars.h"

#include <cx/utils/compare.h>

void barSpan(sa_BarSeries list, int32 series, int32 cat, int32* from, int32* to)
{
    BarSeries* s = list.a[series];
    *from        = 0;
    if (s->style.stacked) {
        for (int32 i = 0; i < series; i++) {
            if (list.a[i]->style.stacked)
                *from += list.a[i]->values.a[cat];
        }
    }
    *to = *from + s->values.a[cat];
}

int32 barTop(sa_BarSeries list, int32 ncategories)
{
    int32 top = 1;
    for (int32 s = 0; s < saSize(list); s++) {
        for (int32 i = 0; i < ncategories; i++) {
            int32 from, to;
            barSpan(list, s, i, &from, &to);
            top = max(top, to);
        }
    }
    return top;
}

int32 barTickStep(int32 top, int32 height, int32 minpx)
{
    static const int32 mult[] = { 1, 2, 5 };
    for (int64 pow = 1;; pow *= 10) {
        for (int i = 0; i < 3; i++) {
            if (pow * mult[i] * height >= (int64)minpx * top)
                return (int32)(pow * mult[i]);
        }
    }
}
