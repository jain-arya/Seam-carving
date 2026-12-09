# Seam Carving

## Approach

The image is stored in a dynamically allocated 1D pixel array. The energy of each pixel is calculated using horizontal and vertical neighboring pixels. Dynamic Programming is then used to find the minimum-energy vertical seam, which is removed repeatedly until the target width is reached. The image is transposed and the same process is applied to reduce the height.

## Data Structures & Algorithms
* Custom `ImageData` structure for storing image pixels.
* Arrays for energy, DP table, and seam.
* Dynamic Programming for minimum-energy seam selection.
* Image transposition to reuse vertical seam removal for height reduction.

## Optimization
Only the required seam is removed in each iteration, and the same vertical seam algorithm is reused for both dimensions through transposition.

## Compilation
Requires OpenCV 4.
```bash
g++ seam_carving.cpp -o seam_carving $(pkg-config --cflags --libs opencv4)
```

## Execution
```bash
./seam_carving
```

Enter the input image, target width, target height, visualization choice (`y/n`), and output filename when prompted.
---

