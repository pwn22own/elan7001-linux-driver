/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 pwn22own */
#define main elan_benchmark_main
#include "elan_sift.cpp"
#undef main

#include "elan_sift.h"

struct elan_template {
    Features features;
};

extern "C" {

const char *elan_sift_version(void)
{
    return "0.1.0-experimental";
}

elan_template *elan_sift_extract(
    const uint16_t *background,
    const uint16_t *frames,
    int width,
    int height,
    int count)
{
    if (!background || !frames ||
        width != 96 || height != 96 ||
        count != 5)
        return nullptr;

    try {
        Mat delta(height,width,CV_32F);
        int pixels=width*height;

        for (int y=0;y<height;y++) {
            for (int x=0;x<width;x++) {
                int pos=y*width+x;
                float values[5];

                for (int i=0;i<5;i++)
                    values[i]=frames[i*pixels+pos];

                sort(values,values+5);

                delta.at<float>(y,x)=
                    values[2]-background[pos];
            }
        }

        Mat image=normalize_image(delta);

        resize(image,image,Size(192,192),
               0,0,INTER_CUBIC);

        auto sift=SIFT::create(
            500,3,0.02,10,1.6
        );

        auto result=make_unique<elan_template>();

        sift->detectAndCompute(
            image,noArray(),
            result->features.points,
            result->features.descriptors
        );

        if (result->features.descriptors.empty())
            return nullptr;

        return result.release();

    } catch (...) {
        return nullptr;
    }
}

elan_template *elan_sift_load_capture(
    const char *directory)
{
    if (!directory)
        return nullptr;

    try {
        auto result=make_unique<elan_template>();
        result->features=extract(directory);

        if (result->features.descriptors.empty())
            return nullptr;

        return result.release();

    } catch (...) {
        return nullptr;
    }
}

int elan_sift_compare(
    const elan_template *a,
    const elan_template *b)
{
    if (!a || !b)
        return -1;

    try {
        return compare_features(
            a->features,b->features
        );
    } catch (...) {
        return -1;
    }
}

int elan_sift_keypoints(
    const elan_template *t)
{
    return t ? t->features.points.size() : -1;
}

void elan_sift_free(elan_template *t)
{
    delete t;
}

}

#include <cstring>
#include <cmath>
#include <limits>

static constexpr uint32_t TEMPLATE_MAGIC = 0x4E414C45;
static constexpr uint32_t TEMPLATE_VERSION = 1;
static constexpr size_t HEADER_SIZE = 16;
static constexpr size_t ROW_SIZE = 7*4 + 128*4;

static void put_u32(uint8_t *p,uint32_t v)
{
    for (int i=0;i<4;i++)
        p[i]=(v>>(8*i))&255;
}

static uint32_t get_u32(const uint8_t *p)
{
    uint32_t v=0;

    for (int i=0;i<4;i++)
        v|=uint32_t(p[i])<<(8*i);

    return v;
}

static void put_float(uint8_t *p,float v)
{
    uint32_t bits;
    memcpy(&bits,&v,4);
    put_u32(p,bits);
}

static float get_float(const uint8_t *p)
{
    uint32_t bits=get_u32(p);
    float v;
    memcpy(&v,&bits,4);
    return v;
}

extern "C" {

size_t elan_sift_template_size(
    const elan_template *t)
{
    if (!t)
        return 0;

    size_t n=t->features.points.size();
    const Mat& d=t->features.descriptors;

    if (n<1 || n>2048 ||
        d.rows!=static_cast<int>(n) ||
        d.cols!=128 ||
        d.type()!=CV_32F)
        return 0;

    return HEADER_SIZE+n*ROW_SIZE;
}

int elan_sift_serialize(
    const elan_template *t,
    uint8_t *buffer,
    size_t size)
{
    size_t needed=elan_sift_template_size(t);

    if (!needed || !buffer || size!=needed)
        return -1;

    size_t n=t->features.points.size();

    put_u32(buffer,TEMPLATE_MAGIC);
    put_u32(buffer+4,TEMPLATE_VERSION);
    put_u32(buffer+8,n);
    put_u32(buffer+12,128);

    uint8_t *p=buffer+HEADER_SIZE;

    for (size_t i=0;i<n;i++) {

        const auto& k=t->features.points[i];

        put_float(p,k.pt.x);
        put_float(p+4,k.pt.y);
        put_float(p+8,k.size);
        put_float(p+12,k.angle);
        put_float(p+16,k.response);

        put_u32(p+20,static_cast<uint32_t>(k.octave));
        put_u32(p+24,static_cast<uint32_t>(k.class_id));

        p+=28;

        const float *d=
            t->features.descriptors.ptr<float>(i);

        for (int j=0;j<128;j++)
            put_float(p+j*4,d[j]);

        p+=128*4;
    }

    return 0;
}

elan_template *elan_sift_deserialize(
    const uint8_t *buffer,
    size_t size)
{
    if (!buffer || size<HEADER_SIZE)
        return nullptr;

    if (get_u32(buffer)!=TEMPLATE_MAGIC ||
        get_u32(buffer+4)!=TEMPLATE_VERSION ||
        get_u32(buffer+12)!=128)
        return nullptr;

    uint32_t n=get_u32(buffer+8);

    if (n<1 || n>2048 ||
        size!=HEADER_SIZE+n*ROW_SIZE)
        return nullptr;

    try {

        auto t=make_unique<elan_template>();

        t->features.points.reserve(n);

        t->features.descriptors=
            Mat(n,128,CV_32F);

        const uint8_t *p=buffer+HEADER_SIZE;

        for (uint32_t i=0;i<n;i++) {

            float v[5];

            for (int j=0;j<5;j++) {
                v[j]=get_float(p+j*4);

                if (!std::isfinite(v[j]))
                    return nullptr;
            }

            if (v[0]<0 || v[0]>=192 ||
                v[1]<0 || v[1]>=192 ||
                v[2]<=0 || v[2]>512 ||
                v[3]<0 || v[3]>=360)
                return nullptr;

            t->features.points.emplace_back(
                v[0],v[1],v[2],v[3],v[4],
                static_cast<int32_t>(get_u32(p+20)),
                static_cast<int32_t>(get_u32(p+24))
            );

            p+=28;

            float *d=
                t->features.descriptors.ptr<float>(i);

            for (int j=0;j<128;j++) {
                d[j]=get_float(p+j*4);

                if (!std::isfinite(d[j]) ||
                    d[j]<0 || d[j]>512)
                    return nullptr;
            }

            p+=128*4;
        }

        return t.release();

    } catch (...) {
        return nullptr;
    }
}

}
