#include <iostream>
#include <iomanip>
#include <math.h>
#include <cmath>
#include<msclr\marshal_cppstd.h>
#include <ctime>
#include<stdio.h>
#include<stdlib.h>
#include<omp.h>
#using <mscorlib.dll>
#using <System.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>
using namespace std;
using namespace msclr::interop;

// Function to read an image and convert it to a grayscale array
int* inputImage(int* w, int* h, System::String^ imagePath) //put the size of image in w & h
{
    int* input;


    int OriginalImageWidth, OriginalImageHeight;

    //*********************************************************Read Image and save it to local arrayss*************************	
    //Read Image and save it to local arrayss

    System::Drawing::Bitmap BM(imagePath);

    OriginalImageWidth = BM.Width;
    OriginalImageHeight = BM.Height;
    *w = BM.Width;
    *h = BM.Height;
    int* Red = new int[BM.Height * BM.Width];
    int* Green = new int[BM.Height * BM.Width];
    int* Blue = new int[BM.Height * BM.Width];
    input = new int[BM.Height * BM.Width];
    for (int i = 0; i < BM.Height; i++)
    {
        for (int j = 0; j < BM.Width; j++)
        {
            System::Drawing::Color c = BM.GetPixel(j, i);

            Red[i * BM.Width + j] = c.R;
            Blue[i * BM.Width + j] = c.B;
            Green[i * BM.Width + j] = c.G;

            input[i * BM.Width + j] = ((c.R + c.B + c.G) / 3); //gray scale value equals the average of RGB values

        }

    }
    return input;
}

// Function to create and save an image from a grayscale array
void createImage(int* image, int width, int height, System::String^ outputFileName)
{
    System::Drawing::Bitmap MyNewImage(width, height);


    for (int i = 0; i < MyNewImage.Height; i++)
    {
        for (int j = 0; j < MyNewImage.Width; j++)
        {
            //i * OriginalImageWidth + j
            if (image[i * width + j] < 0)
            {
                image[i * width + j] = 0;
            }
            if (image[i * width + j] > 255)
            {
                image[i * width + j] = 255;
            }
            System::Drawing::Color c = System::Drawing::Color::FromArgb(image[i * MyNewImage.Width + j], image[i * MyNewImage.Width + j], image[i * MyNewImage.Width + j]);
            MyNewImage.SetPixel(j, i, c);
        }
    }


    MyNewImage.Save("..//Data//Output//" + outputFileName + ".png");
    std::string output = marshal_as<std::string>(outputFileName);
    cout << "result Image Saved " << output << endl;
}


// Function to convert a vector to a matrix
int** vectorToPaddedMatrix(int* vector, int rows, int cols, int kernelSize) {
    // Convert the vector into a 2D matrix
    int** matrix = new int* [rows];
    for (int i = 0; i < rows; i++) {
        matrix[i] = new int[cols];
        for (int j = 0; j < cols; j++) {
            matrix[i][j] = vector[i * cols + j];
        }
    }
    cout << (rows * cols) << endl;
    /*
    // Print the original matrix
    cout << "Original Matrix:" << endl;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            cout << setw(4) << matrix[i][j] << " ";
        }
        cout << endl;
    }
    */

    // Pad the image with the ceil of the half of the kenel size for each side (3 pixels for a 7 * 7 filter)
    int padding = static_cast<int>(ceil(kernelSize / 2.0)); // Calculate padding size

    // Add the white pixels to the matrix (6 additional cols, and 6 additional rows for a 7*7 filter)
    int paddedRows = rows + 2 * padding;
    int paddedCols = cols + 2 * padding;

    int** paddedImageMatrix = new int* [paddedRows];

    // Initialize padded matrix with zeros
    for (int i = 0; i < paddedRows; ++i) {
        paddedImageMatrix[i] = new int[paddedCols];
        for (int j = 0; j < paddedCols; j++) {
            paddedImageMatrix[i][j] = 0;
        }
    }

    // Copy image matrix to padded matrix with symmetric padding
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            paddedImageMatrix[i + padding][j + padding] = matrix[i][j];
        }
    }
    /*
     // Print the padded matrix
     cout << "\nPadded Matrix:" << endl;
     for (int i = 0; i < paddedRows; i++) {
         for (int j = 0; j < paddedCols; j++) {
             cout << setw(4)<< paddedImageMatrix[i][j] << " ";
         }
         cout << endl;
     }
     */
    return paddedImageMatrix;
}

// Function to initialize a kernel filter
int** initializeKernel(int kernelSize)
{
    int KERNEL_HEIGHT = kernelSize;
    int KERNEL_WIDTH = kernelSize;
    int KERNEL_SIZE = KERNEL_HEIGHT * KERNEL_WIDTH;

    // Allocate memory for the filter
    int** Filter = new int* [KERNEL_HEIGHT];
    for (int i = 0; i < KERNEL_HEIGHT; i++) {
        Filter[i] = new int[KERNEL_WIDTH]();
    }

    int center_i = KERNEL_HEIGHT / 2;  // Calculate center index for height
    int center_j = KERNEL_WIDTH / 2;   // Calculate center index for width

    // Initialize filter coefficients
    for (int i = 0; i < KERNEL_HEIGHT; i++) {
        for (int j = 0; j < KERNEL_WIDTH; j++) {
            if (i == center_i && j == center_j) {
                Filter[i][j] = KERNEL_HEIGHT - 1 + KERNEL_WIDTH - 1;  // Center coefficient
            }
            else if (i == center_i || j == center_j) {
                Filter[i][j] = -1;  // Surrounding coefficients
            }
        }
    }
    return Filter;
}


// Function to convert a matrix to a vector
int* matrixToVector(int height, int width, int** paddedImgMatrix) {
    int* paddedImgVector = new int[height * width];
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            paddedImgVector[i * width + j] = paddedImgMatrix[i][j];
        }
    }
    /*
        for (int i = 0; i < height * width; i++) {
            cout << paddedImgVector[i] << " ";
            if (i % width == 0) {
                cout << endl;
            }
        }
        */
    return paddedImgVector;
}



// Main function
int main(int argc, char** argv)
{
    int ImageWidth = 0, ImageHeight = 0, start_s, stop_s, TotalTime = 0, kernelSize;

    // User input for kernel size
    cout << "Enter kernel size: ";
    cin >> kernelSize;
    int** Filter = initializeKernel(kernelSize);


    // Print the initialized kernel
    for (int i = 0; i < kernelSize; i++) {
        for (int j = 0; j < kernelSize; j++) {
            std::cout << Filter[i][j] << "\t";
        }
        std::cout << std::endl;
    }



    string img;
    cout << "Enter image path: ";
    cin >> img;
    size_t dotPosition = img.find_last_of(".");
    System::String^ imagePath = marshal_as<System::String^>("..//Data//Input//" + img);

    // Read image and convert to grayscale
    int* imageData = inputImage(&ImageWidth, &ImageHeight, imagePath);

    cout << "Height: " << ImageHeight << ", width: " << ImageWidth << "\n";

    // Pad the image matrix with zeros
    int** paddedImgMatrix = vectorToPaddedMatrix(imageData, ImageHeight, ImageWidth, kernelSize);
    int paddedImageSize = ImageHeight + (kernelSize / 2);
    int sum = 0;
    int paddingPixels = kernelSize / 2;
    int endHeightConvolution = ImageHeight + paddingPixels;
    int endWidthConvolution = ImageWidth + paddingPixels;
    int** newImgMatrix = (int**)malloc(ImageHeight * sizeof(int));
    int nthreads = 8;

    // Allocate memory for the new image matrix
    for (int i = 0; i < ImageHeight; i++)
    {
        newImgMatrix[i] = (int*)malloc(ImageWidth * sizeof(int));
    }

    int numCores = omp_get_num_procs();
    cout << "Available Cores: " << (numCores) << "\n";


    start_s = clock();

    // Calculate the block size based on the image size and number of cores
    int nCores = omp_get_num_procs();  // Get the number of available cores
    int blockSize = std::sqrt((ImageHeight * ImageWidth) / nCores);  // Calculate the block size

#pragma omp parallel for schedule(guided) num_threads(nCores)

    // Excluding the padding pixels 
    for (int i = paddingPixels; i < endHeightConvolution; i++)
    {
        for (int j = paddingPixels; j < endWidthConvolution; j++)
        {
            sum = 0;

            for (int k = 0; k < kernelSize; k++)
            {
                for (int l = 0; l < kernelSize; l++)
                {
                    sum += Filter[k][l] * paddedImgMatrix[i - paddingPixels + k][j - paddingPixels + l];
                }
            }
            newImgMatrix[i - paddingPixels][j - paddingPixels] = sum;
        }
    }


    // Convert the new image matrix to a vector
    imageData = matrixToVector(ImageHeight, ImageWidth, newImgMatrix);

    stop_s = clock();
    TotalTime += (stop_s - start_s) / double(CLOCKS_PER_SEC) * 1000;
    // Save the result image
    std::string filenameWithoutExt = (dotPosition != std::string::npos) ? img.substr(0, dotPosition) : img;
    System::String^ finalOutput = marshal_as<System::String^>(filenameWithoutExt + "_kernel_" + std::to_string(kernelSize) + "_filtered");
    createImage(imageData, ImageWidth, ImageHeight, finalOutput);
    cout << "Time taken for convolution using openMP: " << TotalTime << endl;

    for (int i = 0; i < kernelSize; i++) {
        delete[] Filter[i];
    }
    delete[] Filter;

    free(imageData);
    return 0;
}
