/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 pwn22own */
#include <glib.h>
#include <gio/gio.h>
#include <stdio.h>

#include "fprint.h"
#include "fpi-print.h"
#include "elan_sift.h"

int main(void)
{
    GError *error = NULL;
    GVariantBuilder builder;

    g_variant_builder_init(
        &builder, G_VARIANT_TYPE("aay"));

    for (int i = 0; i < 5; i++) {
        gchar *path = g_strdup_printf(
            "native-gallery/template-%02d.elan", i);

        gchar *data = NULL;
        gsize size = 0;

        if (!g_file_get_contents(
                path, &data, &size, &error))
            g_error("%s", error->message);

        elan_template *t = elan_sift_deserialize(
            (const uint8_t *)data, size);

        if (!t)
            g_error("Invalid template: %s", path);

        printf("Template %d: %d points, %zu bytes\n",
               i, elan_sift_keypoints(t), size);

        elan_sift_free(t);

        g_variant_builder_add_value(
            &builder,
            g_variant_new_fixed_array(
                G_VARIANT_TYPE_BYTE,
                data, size, 1));

        g_free(data);
        g_free(path);
    }

    g_autoptr(GVariant) payload =
        g_variant_ref_sink(
            g_variant_new(
                "(s@aay)",
                "ELAN-SIFT-V1",
                g_variant_builder_end(&builder)));

    g_autoptr(FpPrint) original =
        g_object_ref_sink(
            g_object_new(
                FP_TYPE_PRINT,
                "driver", "elanspi",
                "device-id", "experimental-test",
                "device-stored", FALSE,
                "fpi-type", FPI_PRINT_RAW,
                "fpi-data", payload,
                NULL));

    GDate *date = g_date_new_dmy(
        16, G_DATE_DECEMBER, 2026);

    g_object_set(
        original,
        "finger", FP_FINGER_RIGHT_INDEX,
        "username", "sift-test",
        "enroll-date", date,
        NULL);

    g_date_free(date);

    g_autofree guchar *serialized = NULL;
    gsize length = 0;

    if (!fp_print_serialize(
            original, &serialized, &length, &error))
        g_error("%s", error->message);

    printf("\nFpPrint size: %zu bytes\n", length);

    g_autoptr(FpPrint) restored =
        fp_print_deserialize(
            serialized, length, &error);

    if (!restored)
        g_error("%s", error->message);

    g_autoptr(GVariant) recovered = NULL;

    g_object_get(
        restored, "fpi-data", &recovered, NULL);

    if (!recovered ||
        !g_variant_equal(payload, recovered))
        g_error("Payload mismatch");

    g_autoptr(GVariant) gallery =
        g_variant_get_child_value(recovered, 1);

    const char *probes[] = {
        "../experiment28-1797429887/right-index-finger/1",
        "../experiment28-1797429887/right-middle-finger/1",
        "../experiment28-1797429887/right-thumb/1"
    };

    const char *labels[] = {
        "INDEX", "MIDDLE", "THUMB"
    };

    int passed = 0;

    printf("\n=== RESTORED GALLERY MATCHING ===\n");

    for (int p = 0; p < 3; p++) {

        elan_template *probe =
            elan_sift_load_capture(probes[p]);

        if (!probe)
            g_error("Probe extraction failed");

        int best = 0;

        for (gsize i = 0;
             i < g_variant_n_children(gallery); i++) {

            g_autoptr(GVariant) item =
                g_variant_get_child_value(gallery, i);

            gsize size = 0;

            const uint8_t *data =
                g_variant_get_fixed_array(
                    item, &size, 1);

            elan_template *ref =
                elan_sift_deserialize(data, size);

            if (!ref)
                g_error("Template restoration failed");

            int score = elan_sift_compare(probe, ref);

            elan_sift_free(ref);

            if (score < 0)
                g_error("Comparison failed");

            if (score > best)
                best = score;

            printf("%s template=%zu score=%d\n",
                   labels[p], i, score);
        }

        elan_sift_free(probe);

        gboolean ok = p == 0 ? best >= 5 : best < 5;

        passed += ok;

        printf("%s BEST=%d RESULT=%s\n\n",
               labels[p], best, ok ? "PASS" : "FAIL");
    }

    printf("=== FINAL RESULTS ===\n");
    printf("Payload integrity: PASS\n");
    printf("FpPrint equality: %s\n",
           fp_print_equal(original, restored)
           ? "PASS" : "FAIL");
    printf("Restored templates: %zu\n",
           g_variant_n_children(gallery));
    printf("Recognition: %d/3\n", passed);
    printf("Errors: %d\n", 3-passed);

    return passed == 3 &&
           fp_print_equal(original, restored) ? 0 : 1;
}
