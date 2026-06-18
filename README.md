# Low-Level BMP Image Processing Engine

A zero-dependency, bare-metal C/C++ image processing engine. This project demonstrates raw memory management, mathematical modeling, and algorithmic optimization by directly parsing, filtering, and manipulating `.bmp` files at the byte level without utilizing any external computer vision libraries (e.g., OpenCV).

## Project Architecture

The repository is divided into two core modules:

### 1. Spatial Filtering (`/Spatial_Filtering`)
Applies custom 3x3 convolution matrices directly to the pixel data to manipulate the image in the spatial domain.
* **Implemented Filters:**
  * Mean Filter (Noise Reduction)
  * Weighted Mean Filter
  * Min / Max Filters
* **Input/Output:** Processes `biber.bmp` and generates individual filtered outputs.

### 2. Color Space Transformations & Histogram Equalization (`/Color_Space_Transformations`)
Focuses on the mathematical conversion of color signals and contrast optimization.
* **Color Space Math:** Converts standard RGB signals into **HSI** and **YCbCr** formats.
* **Histogram Equalization:** Equalizes the histograms of RGB, HSI (Intensity channel), and YCbCr (Luminance channel) independently to maximize image contrast.
* **Analytical Benchmarking:** Calculates Mean Squared Error (MSE), Signal-to-Noise Ratio (SNR), and Peak Signal-to-Noise Ratio (PSNR) to verify the performance and accuracy of the transformations.
* **Input/Output:** Processes the standard `lena.bmp` test image.

## How to Build & Run

Since there are no external dependencies, both modules can be compiled using standard GCC.

**For Spatial Filtering:**
```bash
cd Spatial_Filtering
gcc main.c -o spatial_filter -lm
./spatial_filter
For Color Space Transformations:

Bash
cd Color_Space_Transformations
gcc main.c -o color_transform -lm
./color_transform
(Note: Added visual comparisons of the original and processed images here for quick reference.)
