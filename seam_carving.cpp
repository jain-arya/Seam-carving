#include <iostream>
#include <opencv2/opencv.hpp>
using namespace std;

struct ImageData{
    int height;
    int width;
    unsigned char* pixels;
};

unsigned char* allocatePixels(int height, int width){
    return new unsigned char[height * width * 3];
}

void freePixels(unsigned char* pixels){
    delete[] pixels;
}

int indexOf(int row, int col, int channel, int width){
    return (row * width + col) * 3 + channel;
}

ImageData* createImage(int height, int width){
    ImageData* image = new ImageData;
    image->height = height;
    image->width = width;
    image->pixels = allocatePixels(height, width);
    return image;
}

void destroyImage(ImageData* image){
    if(image == NULL){
        return;
    }
    freePixels(image->pixels);
    delete image;
}

ImageData* loadImage(const char* filename){
    cv::Mat input = cv::imread(filename, cv::IMREAD_COLOR);
    if(input.empty()){
        return NULL;
    }

    int height = input.rows;
    int width = input.cols;
    ImageData* image = createImage(height, width);
    for(int i = 0; i < height; i++){
        for(int j = 0; j < width; j++){
            cv::Vec3b pixel = input.at<cv::Vec3b>(i, j);
            int idx = indexOf(i, j, 0, width);
            image->pixels[idx] = pixel[2];
            image->pixels[idx + 1] = pixel[1];
            image->pixels[idx + 2] = pixel[0];
        }
    }
    return image;
}

cv::Mat convertToMat(ImageData* image){
    cv::Mat output(image->height, image->width, CV_8UC3);
    for(int i = 0; i < image->height; i++){
        for(int j = 0; j < image->width; j++){
            int idx = indexOf(i, j, 0, image->width);
            output.at<cv::Vec3b>(i, j) = cv::Vec3b(image->pixels[idx + 2], image->pixels[idx + 1], image->pixels[idx]);
        }
    }
    return output;
}

double* allocateEnergy(int height, int width) {
    return new double[height * width];
}

void calculateEnergy(ImageData* image, double* energy){
    int height = image->height;
    int width = image->width;
    for(int i = 0; i < height; i++){
        int top = i - 1;
        int bottom = i + 1;
        if(top < 0){
            top = height - 1;
        }            
        if(bottom >= height){
            bottom = 0;
        }
        for(int j = 0; j < width; j++){
            int left = j - 1;
            int right = j + 1;
            if(left < 0){
                left = width - 1;
            }
            if(right >= width){
                right = 0;
            }
            int leftIdx = indexOf(i, left, 0, width);
            int rightIdx = indexOf(i, right, 0, width);
            int topIdx = indexOf(top, j, 0, width);
            int bottomIdx = indexOf(bottom, j, 0, width);
            double dx = 0.0;
            double dy = 0.0;
            double difference;
            difference = (double)image->pixels[leftIdx] - (double)image->pixels[rightIdx];
            dx += difference * difference;
            difference = (double)image->pixels[leftIdx + 1] - (double)image->pixels[rightIdx + 1];
            dx += difference * difference;
            difference = (double)image->pixels[leftIdx + 2] - (double)image->pixels[rightIdx + 2];
            dx += difference * difference;
            difference = (double)image->pixels[topIdx] - (double)image->pixels[bottomIdx];
            dy += difference * difference;
            difference = (double)image->pixels[topIdx + 1] - (double)image->pixels[bottomIdx + 1];
            dy += difference * difference;
            difference = (double)image->pixels[topIdx + 2] - (double)image->pixels[bottomIdx + 2];
            dy += difference * difference;
            energy[i * width + j] = dx + dy;
        }
    }
}

double* allocateDP(int height, int width) {
    return new double[height * width];
}

void findVerticalSeam(ImageData* image, double* energy, double* dp, int* seam){
    int height = image->height;
    int width = image->width;

    for(int j = 0; j < width; j++){
        dp[j] = energy[j];
    }
    for(int i = 1; i < height; i++){
        for(int j = 0; j < width; j++){
            double minimum = dp[(i - 1) * width + j];
            if(j > 0){
                double value = dp[(i - 1) * width + j - 1];
                if (value < minimum){
                    minimum = value;
                }
            }
            if(j < width - 1){
                double value = dp[(i - 1) * width + j + 1];
                if(value < minimum){
                    minimum = value;
                }
            }
            dp[i * width + j] = energy[i * width + j] + minimum;
        }
    }

    int bestColumn = 0;
    for(int j = 1; j < width; j++){
        if(dp[(height - 1) * width + j] < dp[(height - 1) * width + bestColumn]){
            bestColumn = j;
        }
    }

    seam[height - 1] = bestColumn;
    for(int i = height - 2; i >= 0; i--){
        int current = seam[i + 1];
        bestColumn = current;
        double bestValue = dp[i * width + current];
        if(current > 0){
            double value = dp[i * width + current - 1];
            if(value < bestValue){
                bestValue = value;
                bestColumn = current - 1;
            }
        }
        if(current < width - 1){
            double value = dp[i * width + current + 1];
            if(value < bestValue){
                bestValue = value;
                bestColumn = current + 1;
            }
        }
        seam[i] = bestColumn;
    }
}

ImageData* removeVerticalSeam(ImageData* image, int* seam ){
    int height = image->height;
    int width = image->width;
    ImageData* result = createImage(height, width - 1);
    for(int i = 0; i < height; i++){
        int newColumn = 0;
        for(int j = 0; j < width; j++){
            if(j == seam[i]){
                continue;
            }

            int oldIdx = indexOf(i, j, 0, width);
            int newIdx = indexOf(i, newColumn, 0, width - 1);
            result->pixels[newIdx] = image->pixels[oldIdx];
            result->pixels[newIdx + 1] = image->pixels[oldIdx + 1];
            result->pixels[newIdx + 2] = image->pixels[oldIdx + 2];
            newColumn++;
        }
    }
    return result;
}

cv::Mat showSeam(ImageData* image, int* seam){
    cv::Mat display = convertToMat(image);
    for(int i = 0; i < image->height; i++){
        int j = seam[i];
        display.at<cv::Vec3b>(i, j) = cv::Vec3b(0, 0, 255);
        if(j > 0){
            display.at<cv::Vec3b>(i, j - 1) = cv::Vec3b(0, 0, 255);
        }
        if(j < image->width - 1){
            display.at<cv::Vec3b>(i, j + 1) = cv::Vec3b(0, 0, 255);
        }
    }
    return display;
}

ImageData* removeVerticalSeams(ImageData* image, int targetWidth, int showVisualization){
    while(image->width > targetWidth){
        int height = image->height;
        int width = image->width;
        double* energy = allocateEnergy(height, width);
        double* dp = allocateDP(height, width);
        int* seam = new int[height];

        calculateEnergy(image, energy);

        findVerticalSeam(image, energy, dp, seam);

        if(showVisualization){
            cv::Mat display = showSeam(image, seam);
            cv::imshow("Current Seam", display);
            int key = cv::waitKey(30);
            if(key == 27){
                showVisualization = 0;
                cv::destroyWindow("Current Seam");
            }
        }

        ImageData* newImage = removeVerticalSeam(image, seam);
        delete[] energy;
        delete[] dp;
        delete[] seam;
        destroyImage(image);
        image = newImage;
    }
    return image;
}

ImageData* transposeImage(ImageData* image){
    int oldHeight = image->height;
    int oldWidth = image->width;

    ImageData* result = createImage(oldWidth, oldHeight);

    for(int i = 0; i < oldHeight; i++){
        for(int j = 0; j < oldWidth; j++){
            int oldIdx = indexOf(i, j, 0, oldWidth);
            int newIdx = indexOf(j, i, 0, oldHeight);
            result->pixels[newIdx] = image->pixels[oldIdx];
            result->pixels[newIdx + 1] = image->pixels[oldIdx + 1];
            result->pixels[newIdx + 2] = image->pixels[oldIdx + 2];
        }
    }
    return result;
}

ImageData* seamCarving(ImageData* image, int targetHeight, int targetWidth, int showVisualization){
    image = removeVerticalSeams(image, targetWidth, showVisualization);
    ImageData* transposed = transposeImage(image);
    destroyImage(image);

    transposed = removeVerticalSeams(transposed, targetHeight, showVisualization);
    image = transposeImage(transposed);
    destroyImage(transposed);
    return image;
}

int main() {
    char inputFilename[512];
    cout << "Enter input image filename: ";
    cin >> inputFilename;

    ImageData* image = loadImage(inputFilename);
    if(image == NULL){
        cout << "Error: Could not open image."<< endl;
        return 1;
    }

    cout << endl;
    cout << "Original Width  : " << image->width << endl;
    cout << "Original Height : " << image->height << endl;

    int targetWidth;
    int targetHeight;
    cout << "Enter output width: ";
    cin >> targetWidth;
    cout << "Enter output height: ";
    cin >> targetHeight;

    if(targetWidth <= 0 || targetHeight <= 0){
        cout << "Invalid dimensions." << endl;
        destroyImage(image);
        return 1;
    }

    if(targetWidth > image->width || targetHeight > image->height){
        cout << "Error: This implementation only " << "reduces image dimensions." << endl;
        destroyImage(image);
        return 1;
    }

    char visualizationChoice;
    cout << endl;
    cout << "Show every selected seam? (y/n): ";
    cin >> visualizationChoice;

    int showVisualization = 0;
    if(visualizationChoice == 'y' || visualizationChoice == 'Y'){
        showVisualization = 1;
        cv::namedWindow("Current Seam", cv::WINDOW_AUTOSIZE);
    }
    cout << endl;
    cout << "Starting seam carving..." << endl;

    image = seamCarving(image, targetHeight, targetWidth, showVisualization);
    cv::destroyAllWindows();
    cv::waitKey(30);
    char outputFilename[512];
    cout << endl;
    cout << "Enter output filename: ";
    cin >> outputFilename;
    cv::Mat output = convertToMat(image);
    if(!cv::imwrite(outputFilename, output)){
        cout << "Error: Could not save image." << endl;
        destroyImage(image);
        cv::destroyAllWindows();
        return 1;
    }

    cout << endl;
    cout << "Seam carving completed." << endl;
    cout << "Final Width  : " << image->width << endl;
    cout << "Final Height : " << image->height << endl;
    cout << "Output saved as: " << outputFilename << endl;

    destroyImage(image);
    cv::destroyAllWindows();
    return 0;
}