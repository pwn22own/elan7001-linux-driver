/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 pwn22own */
#include <opencv2/opencv.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/calib3d.hpp>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <vector>
#include <chrono>
#include <stdexcept>
#include <iomanip>

namespace fs = std::filesystem;
using namespace cv;
using namespace std;

struct Features {
    vector<KeyPoint> points;
    Mat descriptors;
};

struct Sample {
    string finger;
    string name;
    Features features;
};

double percentile(vector<float> v, double q)
{
    sort(v.begin(), v.end());
    double pos = q * (v.size() - 1);
    size_t lo = floor(pos);
    size_t hi = ceil(pos);

    return v[lo] +
        (v[hi] - v[lo]) * (pos - lo);
}

Mat normalize_image(const Mat& src)
{
    vector<float> values;

    for (int y = 0; y < src.rows; y++)
        for (int x = 0; x < src.cols; x++)
            values.push_back(src.at<float>(y,x));

    double lo = percentile(values, 0.02);
    double hi = percentile(values, 0.98);

    Mat out(src.size(), CV_8U);

    for (int y = 0; y < src.rows; y++) {
        for (int x = 0; x < src.cols; x++) {
            double v =
                (src.at<float>(y,x)-lo)*255.0 /
                max(hi-lo,1e-8);

            out.at<uchar>(y,x) =
                static_cast<uchar>(clamp(v,0.0,255.0));
        }
    }

    return out;
}

Mat read_image(const fs::path& path)
{
    Mat image = imread(
        path.string(), IMREAD_UNCHANGED
    );

    if (image.empty() ||
        image.rows != 96 ||
        image.cols != 96)
        throw runtime_error(
            "Invalid image: " + path.string()
        );

    image.convertTo(image,CV_32F);

    return image;
}

Mat prepare(const fs::path& folder)
{
    vector<fs::path> files;

    for (const auto& entry :
         fs::directory_iterator(folder)) {
        if (entry.path().extension()==".pgm")
            files.push_back(entry.path());
    }

    sort(files.begin(),files.end());

    Mat bg, final_bg;
    vector<Mat> raw, final_raw;

    for (const auto& p : files) {
        string name=p.filename().string();

        if (name.find("CALIBRATION-BG")!=string::npos) {
            bg=read_image(p);
            raw.clear();
        }
        else if (name.find("PRESS-RAW")!=string::npos) {
            raw.push_back(read_image(p));
        }
        else if (name.find("PRESS-FINAL")!=string::npos) {
            if (!bg.empty() && raw.size()>=5) {
                final_bg=bg.clone();
                final_raw.assign(raw.end()-5,raw.end());
            }
            raw.clear();
        }
    }

    if (final_bg.empty() || final_raw.size()!=5)
        throw runtime_error(
            "Incomplete capture: "+folder.string()
        );

    Mat delta(96,96,CV_32F);

    for (int y=0;y<96;y++) {
        for (int x=0;x<96;x++) {
            float v[5];

            for (int i=0;i<5;i++)
                v[i]=final_raw[i].at<float>(y,x);

            sort(v,v+5);

            delta.at<float>(y,x)=
                v[2]-final_bg.at<float>(y,x);
        }
    }

    Mat image=normalize_image(delta);

    resize(
        image,image,Size(192,192),
        0,0,INTER_CUBIC
    );

    return image;
}

Features extract(const fs::path& folder)
{
    auto sift=SIFT::create(
        500,3,0.02,10,1.6
    );

    Features f;

    sift->detectAndCompute(
        prepare(folder),
        noArray(),
        f.points,
        f.descriptors
    );

    return f;
}

int compare_features(
    const Features& a,
    const Features& b)
{
    if (a.descriptors.rows<2 ||
        b.descriptors.rows<2)
        return 0;

    BFMatcher matcher(NORM_L2);

    vector<vector<DMatch>> forward,reverse;

    matcher.knnMatch(
        a.descriptors,b.descriptors,forward,2
    );

    matcher.knnMatch(
        b.descriptors,a.descriptors,reverse,2
    );

    vector<int> rev(b.descriptors.rows,-1);

    for (const auto& p:reverse) {
        if (p.size()==2 &&
            p[0].distance<0.75*p[1].distance)
            rev[p[0].queryIdx]=p[0].trainIdx;
    }

    vector<Point2f> p1,p2;

    for (const auto& p:forward) {
        if (p.size()!=2)
            continue;

        const auto& m=p[0];

        if (m.distance<0.75*p[1].distance &&
            rev[m.trainIdx]==m.queryIdx) {

            p1.push_back(a.points[m.queryIdx].pt);
            p2.push_back(b.points[m.trainIdx].pt);
        }
    }

    if (p1.size()<3)
        return 0;

    Mat mask;

    Mat transform=estimateAffinePartial2D(
        p1,p2,mask,RANSAC,
        3.0,2000,0.99
    );

    if (transform.empty() || mask.empty())
        return 0;

    return countNonZero(mask);
}

vector<Sample> load_dataset(const fs::path& root)
{
    vector<Sample> samples;

    for (const auto& finger :
         fs::directory_iterator(root)) {

        if (!finger.is_directory())
            continue;

        for (const auto& sample :
             fs::directory_iterator(finger.path())) {

            if (!sample.is_directory())
                continue;

            Sample s;

            s.finger=finger.path().filename().string();
            s.name=sample.path().filename().string();
            s.features=extract(sample.path());

            samples.push_back(move(s));
        }
    }

    sort(samples.begin(),samples.end(),
        [](const Sample& a,const Sample& b) {
            return tie(a.finger,a.name) <
                   tie(b.finger,b.name);
        });

    return samples;
}

int main(int argc,char** argv)
{
    if (argc!=3) {
        cerr<<"Usage: elan_sift OLD NEW\n";
        return 1;
    }

    setNumThreads(2);
    setRNGSeed(42);

    auto started=chrono::steady_clock::now();

    auto old=load_dataset(argv[1]);
    auto probes=load_dataset(argv[2]);

    if (old.size()!=10 || probes.size()!=9)
        throw runtime_error("Unexpected dataset size");

    cout<<"=== NATIVE SIFT ENGINE ===\n";
    cout<<"References: "<<old.size()<<"\n";
    cout<<"Probes: "<<probes.size()<<"\n";

    int genuine=0,accepted=0;
    int impostor=0,false_accept=0;
    int correct=0,rejected=0,errors=0;

    for (const auto& probe:probes) {

        auto t=chrono::steady_clock::now();

        int index_score=0;
        int middle_score=0;

        for (const auto& ref:old) {
            int score=compare_features(
                probe.features,ref.features
            );

            if (probe.finger==ref.finger) {
                genuine++;
                accepted+=(score>=5);
            } else {
                impostor++;
                false_accept+=(score>=5);
            }

            if (ref.finger=="right-index-finger")
                index_score=max(index_score,score);

            if (ref.finger=="right-middle-finger")
                middle_score=max(middle_score,score);
        }

        int best=max(index_score,middle_score);

        string detected="UNKNOWN";

        if (best>=5 && index_score!=middle_score)
            detected=index_score>middle_score ?
                "right-index-finger" :
                "right-middle-finger";

        bool ok;

        if (probe.finger=="right-thumb") {
            ok=detected=="UNKNOWN";
            rejected+=ok;
        } else {
            ok=detected==probe.finger;
            correct+=ok;
        }

        errors+=!ok;

        double ms=chrono::duration<double,milli>(
            chrono::steady_clock::now()-t
        ).count();

        cout<<probe.finger<<" #"<<probe.name
            <<" INDEX="<<index_score
            <<" MIDDLE="<<middle_score
            <<" DETECTED="<<detected
            <<" "<<(ok?"PASS":"FAIL")
            <<" "<<fixed<<setprecision(2)
            <<ms<<"ms\n";
    }

    cout<<"\n=== FINAL RESULTS ===\n";
    cout<<"True matches: "<<accepted<<"/"<<genuine<<"\n";
    cout<<"False matches: "<<false_accept<<"/"<<impostor<<"\n";
    cout<<"Correct identification: "<<correct<<"/6\n";
    cout<<"Unknown rejection: "<<rejected<<"/3\n";
    cout<<"Errors: "<<errors<<"\n";

    cout<<"Runtime: "<<chrono::duration<double>(
        chrono::steady_clock::now()-started
    ).count()<<" sec\n";

    cout<<"=== COMPLETE ===\n";

    return errors==0 ? 0 : 2;
}
