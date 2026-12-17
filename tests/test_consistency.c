/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 pwn22own */
#include <glib.h>
#include <stdio.h>
#include "fprint.h"
#include "elan_sift.h"

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;

    GError *error = NULL;
    gchar *data = NULL;
    gsize size = 0;

    if (!g_file_get_contents(argv[1], &data, &size, &error)) {
        fprintf(stderr, "%s\n", error->message);
        return 1;
    }

    FpPrint *print = fp_print_deserialize(
        (const guchar *)data, size, &error);

    g_free(data);

    if (!print) {
        fprintf(stderr, "Deserialize failed\n");
        return 1;
    }

    GVariant *payload = NULL;
    GVariant *gallery = NULL;
    const gchar *tag = NULL;

    g_object_get(print, "fpi-data", &payload, NULL);

    if (!payload ||
        !g_variant_is_of_type(payload, G_VARIANT_TYPE("(saay)")) ||
        !g_variant_is_normal_form(payload))
        return 1;

    g_variant_get(payload, "(&s@aay)", &tag, &gallery);

    if (g_strcmp0(tag, "ELAN-SIFT-V1") != 0)
        return 1;

    gsize n = g_variant_n_children(gallery);

    if (n != 7)
        return 1;

    elan_template *t[7] = {0};

    for (gsize i = 0; i < n; i++) {
        GVariant *item = g_variant_get_child_value(gallery, i);

        gsize len = 0;
        const guint8 *raw =
            g_variant_get_fixed_array(item, &len, 1);

        t[i] = elan_sift_deserialize(raw, len);
        g_variant_unref(item);

        if (!t[i])
            return 1;

        printf("Template %zu: %d points\n",
               i + 1, elan_sift_keypoints(t[i]));
    }

    int min = 999999, max = 0, sum = 0;
    int accepted = 0, rejected = 0;

    printf("\n=== SCORE MATRIX ===\n");
    printf("       T1   T2   T3   T4   T5   T6   T7\n");

    for (gsize i = 0; i < n; i++) {
        printf("T%zu   ", i + 1);

        for (gsize j = 0; j < n; j++) {
            if (i == j) {
                printf("   - ");
                continue;
            }

            int score = elan_sift_compare(t[i], t[j]);

            if (score < 0)
                return 1;

            printf("%4d ", score);

            min = MIN(min, score);
            max = MAX(max, score);
            sum += score;

            if (score >= 8)
                accepted++;
            else
                rejected++;
        }

        printf("\n");
    }

    printf("\n=== SUMMARY ===\n");
    printf("Comparisons: %d\n", accepted + rejected);
    printf("Minimum: %d\n", min);
    printf("Maximum: %d\n", max);
    printf("Average: %.2f\n", sum / 42.0);
    printf("Accepted >=8: %d\n", accepted);
    printf("Rejected <8: %d\n", rejected);

    for (gsize i = 0; i < n; i++)
        elan_sift_free(t[i]);

    g_variant_unref(gallery);
    g_variant_unref(payload);
    g_object_unref(print);

    return 0;
}
