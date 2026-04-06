#ifndef GAUSSIAN_FILTER_H
#define GAUSSIAN_FILTER_H

typedef struct {
    unsigned char r, g, b, a;
} RGBA;

typedef struct {
    int width;
    int height;
    RGBA *pixels;
} Image;

Image *loadImage(const char *filename);
void saveImage(const char *filename, Image *image);
void createGaussianKernel(int radius, double sigma, double **kernel, double *sum);
Image *createBlurredImage(int radius, Image *image);

#endif
