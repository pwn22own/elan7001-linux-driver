# System Architecture

## Hardware layer

ELAN7001 SPI sensor with experimental GPIO reset,
register initialization and sensor calibration.

## Acquisition layer

Modified libfprint elanspi driver with press-mode
fingerprint acquisition and lifecycle management.

## Image processing

- 96 x 96 sensor resolution
- Five-frame acquisition
- Background subtraction
- Median aggregation
- Percentile normalization
- Image resizing

## Recognition engine

- OpenCV SIFT feature extraction
- Bidirectional descriptor matching
- RANSAC geometric verification
- Multi-sample enrollment
- Native C-compatible API

## Integration layer

The patched libfprint library loads the recognition engine
and communicates with fprintd through the standard Linux
fingerprint authentication stack.

## Template storage

ELAN-SIFT-V1 supports multiple serialized enrollment samples.
Templates contain sensitive biometric information and are not
independently encrypted or cryptographically authenticated.
