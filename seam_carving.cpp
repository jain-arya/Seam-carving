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

