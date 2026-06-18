#define _USE_MATH_DEFINES
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#pragma pack(1)


typedef unsigned char BYTE;

typedef struct _BMPFH
{
    BYTE bfType1;
    BYTE bfType2;
    unsigned int bfSize;
    unsigned short bfReserved1;
    unsigned short bfReserved2;
    unsigned int bfOffBits;
} BMPFH;

typedef struct _BMPIH
{
    unsigned int biSize;
    int biWidth;
    int biHeight;
    unsigned short biPlane;
    unsigned short biBitCount;
    unsigned int biCompression;
    unsigned int biSizeImage;
    int biXPelsPerMeter;
    int biYPelsPerMeter;
    unsigned int biClrUsed;
    unsigned int biClrImportant;

} BMPIH;

typedef struct _HSI
{
    double *intensity;
    double *saturation;
    double *hue;

} HSI;

typedef struct _YCBCR
{
    double *YArr;
    double *CbArr;
    double *CrArr;

} YCBCR;

typedef struct _IMAGE
{
    BMPFH bmpfh;
    BMPIH bmpih;
    BYTE *data;

} IMAGE;

void readImage(IMAGE *image, char *fileName)
{
    FILE *fp;

    fp = fopen(fileName, "rb");

    if (fp == NULL)
    {
        printf("File Open Failed");
        return;
    }

    fread(&(image->bmpfh), sizeof(BMPFH), 1, fp);
    fread(&(image->bmpih), sizeof(BMPIH), 1, fp);
    fseek(fp, image->bmpfh.bfOffBits, SEEK_SET);

    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;

    unsigned int dataSize = (width * 24 + 31) / 32 * 4 * height;
    image->data = (BYTE*) malloc(dataSize);

    if (image->data == NULL)
    {
        printf("Memory Allocation Failed");
        return;
    }

    fread(image->data, dataSize, 1, fp);
    fclose(fp);

}

void writeImage(IMAGE *image, char *filename)
{
    FILE *fp;
    fp = fopen(filename, "wb");

    if (fp == NULL)
    {
        printf("Fİle Open Failed");
        return;
    }

    fwrite(&(image->bmpfh), sizeof(BMPFH), 1, fp);
    fwrite(&(image->bmpih), sizeof(BMPIH), 1, fp);
    
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;

    unsigned int dataSize = (width * 24 + 31) / 32 * 4 * height;
    fwrite(image->data, dataSize, 1, fp);

    fclose(fp);
}

HSI HSITransformation(IMAGE *image)
{
    HSI hsi = {0};
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    unsigned int rowSize = (width * 24 + 31) / 32 * 4;

    hsi.intensity = (double*) malloc(sizeof(double) * width * height);
    if (hsi.intensity == NULL)
    {
        printf("Memory Allocation Failed");
        return hsi;
    }

    hsi.saturation = (double*) malloc(sizeof(double) * width * height);
    if (hsi.saturation == NULL)
    {
        printf("Memory Allocation Failed");
        return hsi;
    }

    hsi.hue = (double*) malloc(sizeof(double) * width * height);
    if (hsi.hue == NULL)
    {
        printf("Memory Allocation Failed");
        return hsi;
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int pixelIndex = i * rowSize + 3 * j;
            double blue = image->data[pixelIndex] / 255.0;
            double green = image->data[pixelIndex + 1] / 255.0;
            double red = image->data[pixelIndex + 2] / 255.0;

            hsi.intensity[i * width + j] = (blue + green + red) / 3.0;

            if (blue + green + red == 0.0)
            {
                hsi.saturation[i * width + j] = 0.0;
            }
            else
            {
                double rgbMin = fmin(fmin(blue, green), red);
                hsi.saturation[i * width + j] = 1 - 3.0 / (blue + green + red) * rgbMin;
            }

            double hue2 = sqrt(pow(red - green, 2) + (red - blue) * (green - blue));
            
            if (hue2 == 0)
            {
                hsi.hue[i * width + j] = 0.0;
            }

            else
            {    
                double hue1 = 0.5 * (2 * red - green - blue);
                double hueAngle = acos(hue1 / hue2) * 180 / M_PI;

                hsi.hue[i * width + j] = blue <= green ? hueAngle : 360 - hueAngle;
            }
        }
    }
    return hsi;
}

YCBCR YCbCrTransformation(IMAGE *image)
{
    YCBCR ycbcr = {0};
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    unsigned int rowSize = (width * 24 + 31) / 32 * 4;

    ycbcr.YArr = (double*) malloc(sizeof(double) * width * height);
    if (ycbcr.YArr == NULL)
    {
        printf("Memory Allocation Failed");
        return ycbcr;
    }
    
    ycbcr.CbArr = (double*) malloc(sizeof(double) * width * height);
    if (ycbcr.CbArr == NULL)
    {
        printf("Memory Allocation Failed");
        return ycbcr;
    }

    ycbcr.CrArr = (double*) malloc(sizeof(double) * width * height);
    if (ycbcr.CrArr == NULL)
    {
        printf("Memory Allocation Failed");
        return ycbcr;
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int pixelIndex = i * rowSize + 3 * j;
            
            double blue = image->data[pixelIndex];
            double green = image->data[pixelIndex + 1];
            double red = image->data[pixelIndex + 2];

            ycbcr.YArr[i * width + j] = 0.299 * red + 0.587 * green + 0.114 * blue;
            ycbcr.CbArr[i * width + j] = 128 - 0.168736 * red - 0.331264 * green + 0.5 * blue;
            ycbcr.CrArr[i * width + j] = 128 + 0.5 * red - 0.418688 * green - 0.081312 * blue;
        }
    }
    return ycbcr;
}

void RGBHistogramEqualization(IMAGE *image)
{
    unsigned int histBlue[256] = {0};
    unsigned int histGreen[256] = {0};
    unsigned int histRed[256] = {0};

    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    unsigned int rowSize = (width * 24 + 31) / 32 * 4;

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int pixelIndex = i * rowSize + 3 * j;
            
            histBlue[image->data[pixelIndex]]++;
            histGreen[image->data[pixelIndex + 1]]++;
            histRed[image->data[pixelIndex + 2]]++;
        }
    }

    double cimulativeB = 0.0;
    double cimulativeG = 0.0;
    double cimulativeR = 0.0;

    double cdfBlue[256] = {0.0};
    double cdfGreen[256] = {0.0};
    double cdfRed[256] = {0.0};

    for (int i = 0; i < 256; i++)
    {
        cdfBlue[i] = histBlue[i] / (double) (width * height) + cimulativeB;
        cimulativeB = cdfBlue[i];

        cdfGreen[i] = histGreen[i] / (double) (width * height) + cimulativeG;
        cimulativeG = cdfGreen[i];

        cdfRed[i] = histRed[i] / (double) (width * height) + cimulativeR;
        cimulativeR = cdfRed[i];
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int pixelIndex = i * rowSize + 3 * j;

            image->data[pixelIndex] = (BYTE) (cdfBlue[image->data[pixelIndex]] * 255 + 0.5);
            image->data[pixelIndex + 1] = (BYTE) (cdfGreen[image->data[pixelIndex + 1]] * 255 + 0.5);
            image->data[pixelIndex + 2] = (BYTE) (cdfRed[image->data[pixelIndex + 2]] * 255 + 0.5);
        }
    }
}

HSI HSIHistogramEqualization(IMAGE *image)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    unsigned int rowSize = (width * 24 + 31) / 32 * 4;

    HSI hsi = HSITransformation(image);
    unsigned int histIntensity[256] = {0};

    for (int i = 0; i < height; i++)
    {
        for(int j = 0; j < width; j++)
        {
            unsigned int index = (int) (hsi.intensity[i * width + j] * 255 + 0.5);

            if (index > 255)
            {
                index = 255;
            }

            histIntensity[index]++;
        }
    }

    double cdfIntensity[256] = {0.0};
    double cimulativeI = 0.0;

    for (int i = 0; i < 256; i++)
    {
        cdfIntensity[i] = histIntensity[i] / (double) (width * height) + cimulativeI;
        cimulativeI = cdfIntensity[i];
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            unsigned int index = (int) (hsi.intensity[i * width + j] * 255 + 0.5);
            if (index > 255)
            {
                index = 255;
            }

            hsi.intensity[i * width + j] = cdfIntensity[index];
        }
    }
    return hsi;
}

YCBCR YCbCrHistogramEqualization(IMAGE *image)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    unsigned int rowSize = (width * 24 + 31) / 32 * 4;

    YCBCR ycbcr = YCbCrTransformation(image);

    unsigned int histY[256] = {0};

    for (int i = 0; i < height; i++)
    {
        for(int j = 0; j < width; j++)
        {
            unsigned int index = (int) (ycbcr.YArr[i * width + j] + 0.5);

            if (index > 255)
            {
                index = 255;
            }

            histY[index]++;
        }
    }

    double cdfY[256] = {0.0};
    double cimulativeY = 0.0;

    for (int i = 0; i < 256; i++)
    {
        cdfY[i] = histY[i] / (double) (width * height) + cimulativeY;
        cimulativeY = cdfY[i];
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            unsigned int index = (int) (ycbcr.YArr[i * width + j] + 0.5);
            if (index > 255)
            {
                index = 255;
            }

            ycbcr.YArr[i * width + j] = cdfY[index] * 255;
        }
    }
    return ycbcr;
}

void HSIToRGB(IMAGE *image, HSI *hsi)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    unsigned int rowSize = (width * 24 + 31) / 32 * 4; 

    BYTE blue;
    BYTE green;
    BYTE red;
    

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            unsigned int index = i * width + j;
            if (hsi->hue[index] < 120)
            {
                int tempBlue = (int) (hsi->intensity[index] * (1 - hsi->saturation[index]) * 255 + 0.5);
                if (tempBlue > 255)
                {
                    tempBlue = 255;
                }

                blue = (BYTE) tempBlue;

                double hueRad = hsi->hue[index] * M_PI / 180.0;

                int tempRed = (int) ((hsi->saturation[index] * cos(hueRad) / (cos(M_PI / 3.0 - hueRad)) + 1) * hsi->intensity[index] * 255 + 0.5);
                if (tempRed > 255)
                {
                    tempRed = 255;
                }
                red = (BYTE) tempRed;

                int tempGreen = (int) (3 * hsi->intensity[index] * 255 - red - blue + 0.5);
                if (tempGreen > 255)
                {
                    tempGreen = 255;
                }
                else if (tempGreen < 0)
                {
                    tempGreen = 0;
                }

                green = tempGreen;
            }

            else if (hsi->hue[index] < 240)
            {
                double tempHue = hsi->hue[index] - 120;
                int tempRed = (int) (hsi->intensity[index] * (1 - hsi->saturation[index]) * 255 + 0.5);
                if (tempRed > 255)
                {
                    tempRed = 255;
                }

                red = (BYTE) tempRed;

                double hueRad = tempHue * M_PI / 180.0;

                int tempGreen = (int) ((hsi->saturation[index] * cos(hueRad) / (cos(M_PI / 3.0 - hueRad)) + 1) * hsi->intensity[index] * 255 + 0.5);
                if (tempGreen > 255)
                {
                    tempGreen = 255;
                }
                green = (BYTE) tempGreen;

                int tempBlue = (int) (3 * hsi->intensity[index] * 255 - red - green + 0.5);
                if (tempBlue > 255)
                {
                    tempBlue = 255;
                }
                else if(tempBlue < 0)
                {
                    tempBlue = 0;
                }

                blue = tempBlue;
            }

            else
            {
                double tempHue = hsi->hue[index] - 240;
                int tempGreen = (int) (hsi->intensity[index] * (1 - hsi->saturation[index]) * 255 + 0.5);
                if (tempGreen > 255)
                {
                    tempGreen = 255;
                }

                green = (BYTE) tempGreen;

                double hueRad = tempHue * M_PI / 180.0;

                int tempBlue = (int) ((hsi->saturation[index] * cos(hueRad) / (cos(M_PI / 3.0 - hueRad)) + 1) * hsi->intensity[index] * 255 + 0.5);
                if (tempBlue > 255)
                {
                    tempBlue = 255;
                }

                blue = (BYTE) tempBlue;

                int tempRed = (int) (3 * hsi->intensity[index] * 255  - blue - green + 0.5);
                if (tempRed > 255)
                {
                    tempRed = 255;
                }
                else if (tempRed < 0)
                {
                    tempRed = 0;
                }
                red = (BYTE) tempRed;
            }
        
            unsigned int pixelIndex = i * rowSize + 3 * j;
            image->data[pixelIndex] = blue;
            image->data[pixelIndex + 1] = green;
            image->data[pixelIndex + 2] = red;

        }
    }
    
}

void YCbCrToRGB(IMAGE *image, YCBCR *ycbcr)
{
    int width = image->bmpih.biWidth;
    int height = image->bmpih.biHeight;
    unsigned int rowSize = (width * 24 + 31) / 32 * 4; 

    BYTE blue;
    BYTE green;
    BYTE red;
    
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            unsigned int index = i * width + j;
            int tempBlue = (int) (ycbcr->YArr[index] + 1.772 * (ycbcr->CbArr[index] - 128) + 0.5);
            if (tempBlue > 255)
            {
                tempBlue = 255;
            }
            
            else if (tempBlue < 0)
            {
                tempBlue = 0;
            }

            blue = (BYTE) tempBlue;

            int tempGreen = (int) (ycbcr->YArr[index] - 0.344136 * (ycbcr->CbArr[index] - 128) - 0.714136 * (ycbcr->CrArr[index] - 128) + 0.5);
            if (tempGreen > 255)
            {
                tempGreen = 255;
            }
            
            else if (tempGreen < 0)
            {
                tempGreen = 0;
            }

            green = (BYTE) tempGreen;

            int tempRed = (int) (ycbcr->YArr[index] + 1.402 * (ycbcr->CrArr[index] - 128) + 0.5);
            if (tempRed > 255)
            {
                tempRed = 255;
            }
            
            else if (tempRed < 0)
            {
                tempRed = 0;
            }

            red = (BYTE) tempRed;

            int pixelIndex = i * rowSize + 3 * j;
            image->data[pixelIndex] = blue;
            image->data[pixelIndex + 1] = green;
            image->data[pixelIndex + 2] = red;
        }
    }

}

void transformationPerformance(IMAGE *original, IMAGE *processed)
{
    int width = original->bmpih.biWidth;
    int height = original->bmpih.biHeight;
    unsigned int rowSize = (width * 24 + 31) / 32 * 4;
    
    double mseSum = 0.0;
    double signalPowerSum = 0.0;

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int index = i * rowSize + 3 * j;

            double originalBlue = original->data[index];
            double processedBlue = processed->data[index];
            double diffBlue = originalBlue - processedBlue;

            double originalGreen = original->data[index + 1];
            double processedGreen = processed->data[index + 1];
            double diffGreen = originalGreen - processedGreen;

            double originalRed = original->data[index + 2];
            double processedRed = processed->data[index + 2];
            double diffRed = originalRed - processedRed;

            mseSum += (diffBlue * diffBlue) + (diffGreen * diffGreen) + (diffRed * diffRed);
            signalPowerSum += (originalBlue * originalBlue) + (originalGreen * originalGreen) + (originalRed * originalRed);
        }

    }

    double totalPanel = width * height * 3;
    double MSE = mseSum / totalPanel;
    double signalPower = signalPowerSum / totalPanel;

    printf("Performance Metrics---------\n");
    if (MSE == 0)
    {
        printf("Images are identical\n");
        return;
    }

    double PSNR = 10 * log10(255 * 255 / MSE);
    double SNR = 10 * log10(signalPower / MSE);

    printf("MSE:    %.4lf\n", MSE);
    printf("SNR:    %.4lf\n", SNR);
    printf("PSNR:   %.4lf\n", PSNR);
    printf("----------------\n");

}

void copyImage(IMAGE *src, IMAGE *dest)
{
    *dest = *src;
    
    int width = src->bmpih.biWidth;
    int height = src->bmpih.biHeight;
    unsigned int dataSize = (width * 24 + 31) / 32 * 4 * height;
    
    dest->data = (BYTE*) malloc(dataSize);
    memcpy(dest->data, src->data, dataSize);
}

int main()
{
    IMAGE imageOriginal = {0};
    IMAGE imageProcessed = {0};

    readImage(&imageOriginal, "lena.bmp");
    copyImage(&imageOriginal, &imageProcessed);

    printf("RGB histogram equalization\n");
    RGBHistogramEqualization(&imageProcessed);
    writeImage(&imageProcessed, "lena_rgb_equalized.bmp");
    transformationPerformance(&imageOriginal, &imageProcessed);

    copyImage(&imageOriginal, &imageProcessed);
    HSI hsi = HSIHistogramEqualization(&imageProcessed);
    HSIToRGB(&imageProcessed, &hsi);
    writeImage(&imageProcessed, "lena_hsi_equalized.bmp");
    printf("HSI histogram equalization\n");
    transformationPerformance(&imageOriginal, &imageProcessed);

    copyImage(&imageOriginal, &imageProcessed);
    YCBCR ycbcr = YCbCrHistogramEqualization(&imageProcessed);
    YCbCrToRGB(&imageProcessed, &ycbcr);
    writeImage(&imageProcessed, "lena_ycbcr_equalized.bmp");
    printf("YCbCr histogram equalization\n");
    transformationPerformance(&imageOriginal, &imageProcessed);

    if (hsi.intensity != NULL)
    {
        free(hsi.intensity);
    }

    if (hsi.saturation != NULL)
    {
        free(hsi.saturation);
    }

    if (hsi.hue != NULL)
    {
        free(hsi.hue);
    }

    if (ycbcr.YArr != NULL)
    {
        free(ycbcr.YArr);
    }

    if (ycbcr.CbArr != NULL)
    {
        free(ycbcr.CbArr);
    }

    if (ycbcr.CrArr != NULL)
    {
        free(ycbcr.CrArr);
    }
    
    if (imageOriginal.data != NULL)
    {
        free(imageOriginal.data);
    }

    if (imageProcessed.data != NULL)
    {
        free(imageProcessed.data);
    }

    return 0;
}