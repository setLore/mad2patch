#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char u8; typedef unsigned u32;
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
#include "rate.inc"
int main(void) {
    static u8 dev[0x100], l[0x20]; static int m[][4] = { {1280,720,50,22},{1280,720,60,22},{1280,720,144,22},{800,600,60,22},{800,600,75,22},{800,600,56,22},{1920,1080,24,22},{1920,1080,60,22},{1920,1080,143,22},{1920,1080,144,22},{1920,1080,120,22} };
    *(int *)(l + 8) = 11; *(int **)(l + 0x14) = (int *)m; P(dev, 0x8c) = l; *(int *)(dev + 0xa4) = 144;
    int t[][2] = { {1920,1080},{800,600},{1280,720},{1024,768},{1920,1080} }; for (int i = 0; i < 5; i++) { *(int *)(dev + 0x18) = t[i][0]; *(int *)(dev + 0x1c) = t[i][1]; if (!i) *(int *)(dev + 0x48) = 24; rate(dev); printf("%d x %d: %d Hz\n", t[i][0], t[i][1], *(int *)(dev + 0x48)); if (i == 1) *(int *)(dev + 0xa4) = 75; }
    *(int *)(dev + 0x38) = 1; *(int *)(dev + 0x48) = 0; rate(dev); printf("window: %d\n", *(int *)(dev + 0x48)); return 0; }
