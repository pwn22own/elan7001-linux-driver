/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 pwn22own */
#include "elan_sift.h"
#include <stdio.h>

int main(int argc,char **argv)
{
    if (argc!=4)
        return 1;

    printf("Version: %s\n",elan_sift_version());

    elan_template *a=elan_sift_load_capture(argv[1]);
    elan_template *b=elan_sift_load_capture(argv[2]);
    elan_template *c=elan_sift_load_capture(argv[3]);

    if (!a || !b || !c) {
        fprintf(stderr,"Extraction failed\n");
        elan_sift_free(a);
        elan_sift_free(b);
        elan_sift_free(c);
        return 2;
    }

    printf("Reference points: %d\n",
           elan_sift_keypoints(a));

    printf("Genuine points: %d\n",
           elan_sift_keypoints(b));

    printf("Impostor points: %d\n",
           elan_sift_keypoints(c));

    int genuine=elan_sift_compare(b,a);
    int impostor=elan_sift_compare(c,a);

    printf("Genuine score: %d\n",genuine);
    printf("Impostor score: %d\n",impostor);

    elan_sift_free(a);
    elan_sift_free(b);
    elan_sift_free(c);

    int ok=genuine>=5 && impostor>=0 && impostor<5;

    printf("RESULT: %s\n",ok?"PASS":"FAIL");

    return ok?0:3;
}
