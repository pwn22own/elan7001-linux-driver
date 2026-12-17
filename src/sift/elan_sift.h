/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 pwn22own */
#ifndef ELAN_SIFT_H
#define ELAN_SIFT_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct elan_template elan_template;

const char *elan_sift_version(void);

elan_template *elan_sift_extract(
    const uint16_t *background,
    const uint16_t *frames,
    int width,
    int height,
    int count
);

elan_template *elan_sift_load_capture(
    const char *directory
);

int elan_sift_compare(
    const elan_template *a,
    const elan_template *b
);

int elan_sift_keypoints(
    const elan_template *t
);

size_t elan_sift_template_size(
    const elan_template *t
);

int elan_sift_serialize(
    const elan_template *t,
    uint8_t *buffer,
    size_t size
);

elan_template *elan_sift_deserialize(
    const uint8_t *buffer,
    size_t size
);

void elan_sift_free(elan_template *t);

#ifdef __cplusplus
}
#endif
#endif
