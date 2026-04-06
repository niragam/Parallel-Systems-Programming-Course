#include "gaussian_filter.h"
#include <stdlib.h>
#include <stdio.h>

int main(void) {
    const char *inputFilename  = "input_image.png";
    const char *outputFilename = "output_image.png";
    int blurRadius = 5;

    Image *inputImage = loadImage(inputFilename);
    if (inputImage == NULL) {
        fprintf(stderr, "Failed to load image: %s\n", inputFilename);
        return 1;
    }

    printf("Loaded %dx%d image. Applying Gaussian blur (radius=%d)...\n",
           inputImage->width, inputImage->height, blurRadius);

    Image *outputImage = createBlurredImage(blurRadius, inputImage);
    saveImage(outputFilename, outputImage);

    free(inputImage->pixels);
    free(inputImage);
    free(outputImage->pixels);
    free(outputImage);

    return 0;
}
