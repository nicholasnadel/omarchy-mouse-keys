#pragma once
#include <stdbool.h>
#include <stdio.h>

struct tuning {
    bool circles;
    int steps;
    double pointer, scroll;
};
static struct tuning tuning = {true,8,1,1};

static inline void read_settings(const char *file) {
    struct tuning next={true,8,1,1};
    FILE *f=fopen(file,"r");
    if (f) {
        unsigned enabled, steps, pointer, scroll;
        char extra;
        if (fscanf(f,"%3u %3u %3u %3u %c",&enabled,&steps,&pointer,&scroll,&extra)==4 &&
            enabled<=1 && steps>=4 && steps<=16 &&
            pointer>=25 && pointer<=200 && scroll>=25 && scroll<=200)
            next=(struct tuning){enabled,steps,pointer/100.,scroll/100.};
        fclose(f);
    }
    tuning=next;
}
