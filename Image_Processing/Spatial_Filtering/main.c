#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma pack(1)

typedef unsigned char BYTE;

typedef struct _BMPFH
{
    BYTE bfType1;
    BYTE bfType2;
    int bfSize;
    short int bfReserved1;
    short int bfReserved2;
    int bfOffBits;

} BMPFH;

typedef struct _BMPIH
{
    int biSize;
    int biWidth;
    int biHeight;
    short int biPlane;
    short int biBitCount;
    int biCompression;
    int biSizeImage;
    int biXPelsPerMeter;
    int biYPelsPerMeter;
    int biClrUsed;
    int biClrImportant;

} BMPIH;

typedef struct _PALET
{
    BYTE rgbBlue;
    BYTE rgbGreen;
    BYTE rgbRed;
    BYTE rgbReserved;

} PALET;

typedef struct _IMAGE
{
    BMPFH bmpfh;
    BMPIH bmpih;
    PALET *palet;
    BYTE *data;

} IMAGE;

void readImage(IMAGE *image, char *fileName)
{
    FILE *fp;
    fp = fopen(fileName, "rb");

    if (fp == NULL)
    {
        return;
    }

    fread(&(image->bmpfh), sizeof(BMPFH), 1, fp);
    fread(&(image->bmpih), sizeof(BMPIH), 1, fp);

    if (image->bmpih.biBitCount <= 8)
    {
        size_t paletSize = sizeof(PALET) * (1 << image->bmpih.biBitCount);

        image->palet = (PALET*) malloc(paletSize);
        if (image->palet == NULL)
        {
            return;
        }

        fread(image->palet, paletSize, 1, fp);
    }

    size_t dataSize = image->bmpih.biHeight * (image->bmpih.biWidth * image->bmpih.biBitCount + 31) / 32 * 4;
    image->data = (BYTE*) malloc(dataSize);
    if (image->data == NULL)
    {
        return;
    }

    fread(image->data, dataSize, 1, fp);
    fclose(fp);
}

void writeImage(IMAGE* image, char *fileName)
{
    FILE *fp;
    fp = fopen(fileName, "wb");
    
    if (fp == NULL)
    {
        return;
    }

    fwrite(&(image->bmpfh), sizeof(BMPFH), 1, fp);
    fwrite(&(image->bmpih), sizeof(BMPIH), 1, fp);

    if (image->bmpih.biBitCount <= 8)
    {
        size_t paletSize = sizeof(PALET) * (1 << image->bmpih.biBitCount);
        fwrite(image->palet, paletSize, 1, fp);
    }

    size_t dataSize = image->bmpih.biHeight * (image->bmpih.biWidth * image->bmpih.biBitCount + 31) / 32 * 4;
    fwrite(image->data, dataSize, 1, fp);
}

void negativeImage(IMAGE *image)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;

    size_t rowSize = (image->bmpih.biBitCount * width + 31) / 32 * 4;
    int maxIntensity = (1 << image->bmpih.biBitCount) - 1;
    
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + j;
            image->data[index] = maxIntensity - image->data[index];
        }
    }
}

void thresholdImage(IMAGE *image, BYTE T)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;

    size_t rowSize = (image->bmpih.biBitCount * width + 31) / 32 * 4;
    int maxIntensity = (1 << image->bmpih.biBitCount) - 1;
    
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + j;
            if (image->data[index] >= T)
            {
                image->data[index] = maxIntensity;
            }

            else
            {
                image->data[index] = 0;
            }
        }
    }
}

void findMinMax(IMAGE *image, BYTE *fmin, BYTE *fmax)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;

    size_t rowSize = (image->bmpih.biBitCount * width + 31) / 32 * 4;
    int maxIntensity = (1 << image->bmpih.biBitCount) - 1;

    BYTE min = 255;
    BYTE max = 0;

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + j;
            if (min > image->data[index]) min = image->data[index];
            if (max < image->data[index]) max = image->data[index];
        }
    }

    *fmin = min;
    *fmax = max;
}

void stretchImage(IMAGE *image, BYTE gmin, BYTE gmax)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;

    size_t rowSize = (image->bmpih.biBitCount * width + 31) / 32 * 4;
    int maxIntensity = (1 << image->bmpih.biBitCount) - 1;

    BYTE fmin, fmax;
    findMinMax(image, &fmin, &fmax);

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + j;
            image->data[index] = (BYTE) ((image->data[index] - fmin) / (double) (fmax - fmin) * (gmax - gmin) + gmin + 0.5);
        }
    }

}

void changePalet(IMAGE *image)
{
    int paletSize = 1 << image->bmpih.biBitCount;
    for (int i = 0; i < paletSize; i++)
    {
        image->palet[i].rgbBlue = i;
        image->palet[i].rgbGreen = i;
        image->palet[i].rgbRed = 255;
    }
}

void histogramImage8(IMAGE* image, int hist[256])
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    size_t rowSize = (width * 8 + 31) / 32 * 4;

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + j;
            hist[image->data[index]]++;
        }
    }
}

void histogramImage24(IMAGE *image, int hist[3][256])
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    size_t rowSize = (width * 24 + 31) / 32 * 4;

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + 3 * j;

            hist[0][image->data[index]]++;
            hist[1][image->data[index + 1]]++;
            hist[2][image->data[index + 2]]++;

        }
    }
}

void histogramEqualization8(IMAGE *image)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    size_t rowSize = (width * 8 + 31) / 32 * 4;

    int hist[256] = {0};
    histogramImage8(image, hist);
    double cimulative = 0.0;
    double cdf[256] = {0.0};
    for (int i = 0; i < 256; i++)
    {
        cdf[i] = hist[i] / (double) (width * height) + cimulative;
        cimulative = cdf[i]; 
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + j;
            image->data[index] = cdf[image->data[index]] * 255 + 0.5;
        }
    }
}

void histogramEqualization24(IMAGE *image)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    size_t rowSize = (width * 24 + 31) / 32 * 4;

    int hist[3][256] = {0};
    double cdf[3][256] = {0.0};
    histogramImage24(image, hist);

    double cimulative[3] = {0.0};
    for (int i = 0; i < 256; i++)
    {
        cdf[0][i] = hist[0][i] / (double) (width * height) + cimulative[0];
        cimulative[0] = cdf[0][i];

        cdf[1][i] = hist[1][i] / (double) (width * height) + cimulative[1];
        cimulative[1] = cdf[1][i];

        cdf[2][i] = hist[2][i] / (double) (width * height) + cimulative[2];
        cimulative[2] = cdf[2][i];
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + 3 * j;
            image->data[index] = cdf[0][image->data[index]] * 255 + 0.5;
            image->data[index + 1] = cdf[1][image->data[index + 1]] * 255 + 0.5;
            image->data[index + 2] = cdf[2][image->data[index + 2]] * 255 + 0.5;
        }
    }
}

void minFilter(IMAGE *image)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    size_t rowSize = (8 * width + 31) / 32 * 4;

    BYTE *tempData = (BYTE*) malloc(rowSize * height);
    if (tempData == NULL) return;
    memcpy(tempData, image->data, rowSize * height);

    for (int i = 1; i < height - 1; i++)
    {
        for (int j = 1; j < width - 1; j++)
        {
            BYTE minValue = 255;

            for (int dy = -1; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++)
                {
                    int neighbourIndex = (i + dy) * rowSize + j + dx;
                    BYTE neighbourValue = tempData[neighbourIndex];
                    minValue = neighbourValue < minValue ? neighbourValue : minValue;
                }
            }

            image->data[i * rowSize + j] = minValue;

        }
    }

    free(tempData);
}

void maxFilter(IMAGE *image)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    size_t rowSize = (8 * width + 31) / 32 * 4;

    BYTE *tempData = (BYTE*) malloc(rowSize * height);
    if (tempData == NULL) return;

    memcpy(tempData, image->data, rowSize * height);

    for (int i = 1; i < height - 1; i++)
    {
        for (int j = 1; j < width - 1; j++)
        {
            BYTE maxValue = 0;

            for (int dy = -1; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++)
                {
                    int neighbourIndex = (i + dy) * rowSize + j + dx;
                    BYTE neighbourValue = tempData[neighbourIndex];
                    maxValue = neighbourValue > maxValue ? neighbourValue : maxValue;
                }
            }
        
            image->data[i * rowSize + j] = maxValue;
        }
    }

    free(tempData);
}

void meanFilter(IMAGE *image)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    size_t rowSize = (8 * width + 31) / 32 * 4;

    BYTE *tempData = (BYTE*) malloc(rowSize * height);
    if (tempData == NULL) return;
    memcpy(tempData, image->data, rowSize * height);

    for (int i = 1; i < height - 1; i++)
    {
        for (int j = 1; j < width - 1; j++)
        {
            int sum = 0;

            for (int dy = -1; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++)
                {
                    int neighbourIndex = (i + dy) * rowSize + j + dx;
                    sum += tempData[neighbourIndex]; 
                }
            }

            image->data[i * rowSize + j] = (BYTE) (sum / 9.0 + 0.5);
        }
    
    }

    free(tempData);
}

void filterImage(IMAGE *image, int weights[3][3])
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    size_t rowSize = (8 * width + 31) / 32 * 4;

    BYTE *tempData = (BYTE*) malloc(rowSize * height);
    if (tempData == NULL) return;
    memcpy(tempData, image->data, rowSize * height);

    int weightSum = 0;
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            weightSum += weights[i][j];
        }
    }
    if (weightSum == 0) weightSum = 1;

    for (int i = 1; i < height - 1; i++)
    {
        for (int j = 1; j < width - 1; j++)
        {
            int sum = 0;

            for (int dy = -1; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++)
                {
                    int neighbourIndex = (i + dy) * rowSize + j + dx;
                    BYTE neighbourValue = tempData[neighbourIndex];
                    sum += neighbourValue * weights[dy + 1][dx + 1];
                }
            }

            int pixelValue = sum / (double) weightSum + 0.5; 
            if (pixelValue < 0) pixelValue = 0;
            if (pixelValue > 255) pixelValue = 255;
            image->data[i * rowSize + j] = pixelValue;
            
        }
    }

    free(tempData);
}



int main()
{
    IMAGE image = {0};
    readImage(&image, "biber.bmp");

    BYTE laplacianWeights[3][3] = {{ 0, -1,  0}, {-1,  4, -1}, { 0, -1,  0}};
    filterImage(&image, laplacianWeights);
    writeImage(&image, "biber_lapweighted_maean_filter.bmp");

    if (image.palet != NULL)
    {
        free(image.palet);
    }

    if (image.data != NULL)
    {
        free(image.data);
    }

    return 0;
}