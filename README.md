# ELAN7001 — Linux Biometric Driver

<p align="center"><img src="assets/banner.svg" width="100%" alt="ELAN7001"></p>

English | [Русский](README.ru.md)

![Status](https://img.shields.io/badge/status-experimental-orange)
![Platform](https://img.shields.io/badge/platform-Linux-blue)
![Language](https://img.shields.io/badge/language-C%20%2F%20C%2B%2B-blue)
![OpenCV](https://img.shields.io/badge/OpenCV-5.1-green)
![Version](https://img.shields.io/badge/version-0.1.0--alpha-orange)

Experimental Linux fingerprint driver for the ELAN7001 SPI sensor,
featuring native SIFT-based fingerprint recognition and libfprint integration.

## Tested hardware

**Successfully tested on ASUS VivoBook X515JAB / X515JA.**

| Component | Configuration |
|---|---|
| Laptop | ASUS VivoBook X515JAB / X515JA |
| Processor | Intel Core i5-1035G1 |
| RAM | 20 GB |
| Fingerprint sensor | ELAN7001 |
| Interface | SPI |
| Sensor resolution | 96 x 96 |
| Operating system | Arch Linux x86_64 |
| Desktop environment | KDE Plasma |
| Display protocol | Wayland |
| OpenCV | 5.1.0 |
| libfprint | 1.94.100 |

## Overview

An independent research and development project focused on
enabling experimental Linux support for the ELAN7001 fingerprint sensor.

The project combines hardware reverse engineering, Linux system
programming, SPI communication, GPIO control, computer vision,
and biometric authentication integration.

## Features

- ELAN7001 SPI sensor initialization
- GPIO-based hardware reset
- Press-mode fingerprint acquisition
- Background subtraction and image normalization
- OpenCV SIFT feature extraction
- Geometric matching using RANSAC
- Seven-sample fingerprint enrollment
- Native C-compatible recognition API
- Binary fingerprint template serialization
- libfprint and fprintd integration
- KDE Plasma screen unlock
- Experimental sudo and PAM integration
- Automated source build

## Architecture

~~~mermaid
flowchart TD
    A[ELAN7001 SPI Sensor] --> B[GPIO and SPI Transport]
    B --> C[Patched libfprint]
    C --> D[Fingerprint Acquisition]
    D --> E[Image Preprocessing]
    E --> F[OpenCV SIFT Engine]
    F --> G[Template Matching]
    G --> H[fprintd]
    H --> I[KDE Plasma]
    H --> J[PAM / sudo]
~~~

## Build from source

Requirements:

- GCC and G++
- Git
- Meson
- Ninja
- OpenCV 5
- GLib
- libgusb
- libgudev
- Pixman

~~~bash
make build
~~~

Build artifacts:

~~~text
build/libelan-sift.so
build/libfprint-2.so.2.0.0
~~~

The build process retrieves a pinned upstream libfprint revision,
applies the experimental patch and compiles both libraries.

Building does not modify the installed operating system.

## Engineering results

| Test | Result |
|---|---|
| Clean source build | 111/111 completed |
| Fingerprint enrollment | 7/7 samples |
| Live identification sequence | 3/3 expected results |
| Template fault injection | 4/4 expected results |
| Mixed NBIS/SIFT gallery rejection | Passed |
| KDE Plasma screen unlock | Demonstrated |
| sudo fingerprint authentication | Demonstrated |

Selected local experiments demonstrated matching times
of approximately 4-7 milliseconds, excluding acquisition,
feature extraction and authentication overhead.

## Security and limitations

This is an experimental research prototype.

- Tested on one laptop configuration.
- Hardware-specific GPIO assumptions remain.
- No independent biometric security evaluation.
- No liveness detection.
- Population-level false acceptance rates are unknown.
- Biometric templates contain sensitive information.

Not recommended for production or privileged authentication.
Keep password-based authentication available.

## Privacy

Personal fingerprint images, biometric templates and proprietary
Windows driver binaries are excluded from the public source tree.

## Licensing

Original project code in `src/sift/` and project-authored tests
are licensed under the [MIT License](LICENSE).

The libfprint integration patch remains subject to the applicable
upstream libfprint license. See [NOTICE](NOTICE) and
[docs/libfprint-COPYING](docs/libfprint-COPYING).

Third-party dependencies retain their respective licenses.

## Disclaimer

Independent research project. Not affiliated with ASUS,
ELAN Microelectronics or the upstream libfprint project.

## Technical documentation

- [Architecture](docs/ARCHITECTURE.md)
- [Hardware compatibility](docs/HARDWARE.md)
- [Reverse engineering](docs/REVERSE_ENGINEERING.md)
- [Engineering benchmarks](docs/BENCHMARKS.md)
- [Security policy](SECURITY.md)
- [Changelog](CHANGELOG.md)


## Support Development

### ☕ Buy Me a Coffee

Support independent open-source hardware research and future development.

**USDT — TRON (TRC20 only)**

```text
TEe1TMQXeDCVZty1rrwgTba64fciXUzARj
```

Network: TRON / TRC20 only.

Thank you for supporting this project!


<p align="center">
  <img src="assets/donation-qr.png" width="220"
       alt="USDT TRC20 donation QR">
</p>
