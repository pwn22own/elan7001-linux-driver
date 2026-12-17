/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 pwn22own */
#include "fprint.h"
#include <glib.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    GError *error = NULL;
    gchar *data = NULL;
    gsize length = 0;

    if (argc != 3)
        return 1;

    if (!g_file_get_contents(argv[1], &data, &length, &error))
        goto fail;

    FpPrint *stored = fp_print_deserialize(
        (const guchar *)data, length, &error);

    g_free(data);

    if (!stored)
        goto fail;


    data = NULL;
    length = 0;

    if (!g_file_get_contents(argv[2], &data, &length, &error))
        goto fail;

    FpPrint *second = fp_print_deserialize(
        (const guchar *)data, length, &error);

    g_free(data);

    if (!second)
        goto fail;

    FpContext *ctx = fp_context_new();
    GPtrArray *devices = fp_context_get_devices(ctx);
    FpDevice *device = NULL;

    for (guint i = 0; i < devices->len; i++) {
        FpDevice *candidate = g_ptr_array_index(devices, i);

        if (g_strcmp0(fp_device_get_driver(candidate),
                      "elanspi") == 0) {
            device = candidate;
            break;
        }
    }

    if (!device) {
        g_printerr("ELAN device not found\n");
        return 1;
    }

    if (!fp_device_open_sync(device, NULL, &error))
        goto fail;

    GPtrArray *gallery =
        g_ptr_array_new_with_free_func(g_object_unref);

    g_ptr_array_add(gallery, stored);
    g_ptr_array_add(gallery, second);

    g_print("GALLERY SIZE: %u\\n", gallery->len);

    FpPrint *match = NULL;
    FpPrint *probe = NULL;

    gboolean ok = fp_device_identify_sync(
        device, gallery, NULL,
        NULL, NULL,
        &match, &probe, &error);

    if (ok)
        g_print("FINAL RESULT: %s\n",
                match ? "MATCH" : "NO-MATCH");
    else
        g_printerr("IDENTIFY ERROR: %s\n",
                   error ? error->message : "unknown");


    gboolean rejected = !ok &&
        g_error_matches(error, FP_DEVICE_ERROR,
                        FP_DEVICE_ERROR_DATA_INVALID) &&
        error && g_strrstr(error->message, "Mixed NBIS/SIFT");

    GError *close_error = NULL;

    gboolean closed = fp_device_close_sync(
        device, NULL, &close_error);

    g_print("CLOSE RESULT: %s\\n",
            closed ? "OK" : "ERROR");

    g_print("MIXED GALLERY TEST: %s\\n",
            rejected && closed ? "PASS" : "FAIL");

    g_clear_error(&close_error);


    g_clear_object(&match);
    g_clear_object(&probe);
    g_ptr_array_unref(gallery);
    g_object_unref(ctx);
    g_clear_error(&error);

    return rejected && closed ? 0 : 1;

fail:
    g_printerr("ERROR: %s\n",
               error ? error->message : "unknown");
    g_clear_error(&error);
    return 1;
}
