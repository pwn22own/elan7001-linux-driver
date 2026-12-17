/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 pwn22own */
#include <glib.h>
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>

#include "fprint.h"
#include "fpi-print.h"

int main(void)
{
    GError *error = NULL;
    guint passed = 0;

    for (guint stage = 1; stage <= 7; stage++) {
        GVariantBuilder builder;

        g_variant_builder_init(
            &builder, G_VARIANT_TYPE("aay"));

        for (guint i = 0; i < stage; i++) {
            gsize size = 100000 + i * 10000;
            g_autofree guint8 *buffer = g_malloc(size);

            for (gsize j = 0; j < size; j++)
                buffer[j] = (j * 31 + i * 17) & 255;

            g_variant_builder_add_value(
                &builder,
                g_variant_new_fixed_array(
                    G_VARIANT_TYPE_BYTE,
                    buffer, size, 1));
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
                original, &serialized,
                &length, &error)) {
            g_printerr("Serialize: %s\n", error->message);
            return 1;
        }

        g_autoptr(FpPrint) restored =
            fp_print_deserialize(
                serialized, length, &error);

        if (!restored) {
            g_printerr("Deserialize: %s\n", error->message);
            return 1;
        }

        g_autoptr(GVariant) recovered = NULL;

        g_object_get(
            restored, "fpi-data",
            &recovered, NULL);

        gboolean ok =
            recovered &&
            g_variant_is_of_type(
                recovered, G_VARIANT_TYPE("(saay)")) &&
            g_variant_equal(payload, recovered) &&
            fp_print_equal(original, restored);

        printf(
            "Templates=%u SIZE=%zu bytes RESULT=%s\n",
            stage, length, ok ? "PASS" : "FAIL");

        if (!ok)
            return 1;

        passed++;
    }

    printf("\n=== FINAL RESULTS ===\n");
    printf("FpPrint roundtrip: %u/7\n", passed);
    printf("Errors: %u\n", 7 - passed);

    return passed == 7 ? 0 : 1;
}
