#include <iostream>
#include <math.h>
#include <stdlib.h>
#include<string.h>
#include<msclr\marshal_cppstd.h>
#include <ctime>// include this header 
#pragma once

#using <mscorlib.dll>
#using <System.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>
using namespace std;
using namespace msclr::interop;



int* Pad(int* img, int w, int h, int paddingSize)
{
	int WidthPlusPadding = w + 2*paddingSize;
	int HeightPlusPadding = h + 2*paddingSize;
	long long SizeAfterPadding = WidthPlusPadding * HeightPlusPadding;
	int* ImageAfterPadding = new int[SizeAfterPadding]();
	for (int i = 0; i < h; i++)
	{
		for (int j = 0; j < w; j++)
		{
			ImageAfterPadding[(i + paddingSize) * WidthPlusPadding + (j + paddingSize)] = img[i * w + j];
		}
	}
	return ImageAfterPadding;
}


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


int main()
{



	// USER-DEFINED VARS: 
	// img filename under //Data//Input//filename.png
	// kernel size (k*k)
	// kernel size must be odd, image must exist
	// output filename will be same as input filename for simplicity, but under //Data//Output//output_filename_kernelsize.png

	int ImageWidth, ImageHeight;
	int start_s, stop_s, TotalTime = 0;




	// get user inputs
	std::string filename;
	std::cout << "Please enter input filename. (..//Data//Input//*)" << endl;
	std::cin >> filename;
	size_t dotPosition = filename.find_last_of(".");
	std::string filenameWithoutExt = (dotPosition != std::string::npos) ? filename.substr(0, dotPosition) : filename;
	int k;
	std::cout << "Please enter kernel size. (3 for default)" << endl;
	std::cin >> k;


	// load image from path
	System::String^ imagePath = marshal_as<System::String^>("..//Data//Input//" + filename);
	int* imageData = inputImage(&ImageWidth, &ImageHeight, imagePath); 



	// calculate kernel values given kernel size
	/*
	* Examples
	int KERNEL_HEIGHT = 3;
	int KERNEL_WIDTH = 3;
	int KERNEL_SIZE = KERNEL_HEIGHT * KERNEL_WIDTH;
	int *Filter = new int [KERNEL_SIZE] { 0,-1,0,-1,4,-1,0,-1,0 };  // high pass filter

		int KERNEL_HEIGHT = k;
		int KERNEL_WIDTH = k;
		int KERNEL_SIZE = KERNEL_HEIGHT * KERNEL_WIDTH;
		int* Filter = new int [KERNEL_SIZE] {
			0, 0, -1, 0, 0,
				0, -1, -2, -1, 0,
				-1, -2, 16, -2, -1,
				0, -1, -2, -1, 0,
				0, 0, -1, 0, 0
			};  // high pass filter 
	*/
	int KERNEL_HEIGHT = k;
	int KERNEL_WIDTH = k;
	int KERNEL_SIZE = KERNEL_HEIGHT * KERNEL_WIDTH;

	int* Filter = new int[KERNEL_SIZE]();
	std::fill_n(Filter, KERNEL_SIZE, 0);  // Initialize all values to 0

	int center = int(k / 2.0);  // Calculate center index for odd-sized kernel
	// Initialize filter coefficients
	for (int i = 0; i < KERNEL_WIDTH; i++) {
		for (int j = 0; j < KERNEL_HEIGHT; j++) {
			if (i == center && j == center) {
				Filter[i * KERNEL_WIDTH + j] = KERNEL_HEIGHT - 1 + KERNEL_WIDTH - 1;  // Center coefficient
			}
			else if (i == center || j == center) {
				Filter[i * KERNEL_WIDTH + j] = -1;  // Surrounding coefficients
			}
		}
	}
	for (int i = 0; i < KERNEL_HEIGHT; i++) {
		for (int j = 0; j < KERNEL_WIDTH; j++) {
			std::cout << Filter[i * KERNEL_WIDTH + j] << "\t";
		}
		std::cout << std::endl;
	}







	start_s = clock();


	int imageSize = ImageWidth * ImageHeight;


 
	

	// first, we will add padding to the image 
	int* ImagePlusPadding;  

	int paddingSize = int(KERNEL_WIDTH/2.0); // VERY IMPORTANT: ASSUME kernel width and height are equal.
	ImagePlusPadding = Pad(imageData, ImageWidth, ImageHeight, paddingSize);

	// create padded image for demonstration
	int paddedWidth = ImageWidth + 2 * paddingSize;
	int paddedHeight = ImageHeight + 2 * paddingSize;
	System::String^ paddedOutput = marshal_as<System::String^>(filenameWithoutExt + "_size_" + std::to_string(paddingSize) + "_padded");
	createImage(ImagePlusPadding, paddedWidth, paddedHeight, paddedOutput);
	/*for (int i = 0; i < paddedHeight; i++) {
		for (int j = 0; j < paddedWidth; j++) {
			std::cout << ImagePlusPadding[i * paddedWidth + j] << " ";
		}
		std::cout << std::endl;
	} */




	// next, convolve filter kernel and padded image
	int* resultImage = new int[paddedWidth * paddedHeight];
	for (int i = 0; i < ImageHeight; i++) {
		for (int j = 0; j < ImageWidth; j++) {

			int resultPixel = 0;

			for (int k_row = 0; k_row < KERNEL_HEIGHT; k_row++) {
				for (int k_col = 0; k_col < KERNEL_WIDTH; k_col++) {
					resultPixel += ImagePlusPadding[(i + k_row) * paddedWidth + (j + k_col)] * Filter[k_row * KERNEL_HEIGHT + k_col];
				}
			}

			int centerPosRow = int(KERNEL_HEIGHT / 2.0);
			int centerPosCol = int(KERNEL_WIDTH / 2.0);
			resultImage[(i + centerPosRow) * paddedWidth + (j + centerPosCol)] = resultPixel % 255;
			/*
			resultImage[(i + 1) * paddedWidth + (j + 1)] =
				(
					(ImagePlusPadding[(i) * paddedWidth + j] * Filter[0]) +
					(ImagePlusPadding[(i) * paddedWidth + (j + 1)] * Filter[1]) +
					(ImagePlusPadding[(i) * paddedWidth + (j + 2)] * Filter[2]) +
					(ImagePlusPadding[(i + 1) * paddedWidth + (j)] * Filter[3]) +
					(ImagePlusPadding[(i + 1) * paddedWidth + (j + 1)] * Filter[4]) +
					(ImagePlusPadding[(i + 1) * paddedWidth + (j + 2)] * Filter[5]) +
					(ImagePlusPadding[(i + 2) * paddedWidth + (j)] * Filter[6]) +
					(ImagePlusPadding[(i + 2) * paddedWidth + (j + 1)] * Filter[7]) +
					(ImagePlusPadding[(i + 2) * paddedWidth + (j + 2)] * Filter[8])
					
				) % 255;
			*/
		}
	}
	System::String^ finalOutput = marshal_as<System::String^>(filenameWithoutExt + "_kernel_" + std::to_string(KERNEL_HEIGHT) + "_filtered");
	createImage(resultImage, paddedWidth, paddedHeight, finalOutput);


	// finally, calculate time taken
	stop_s = clock();
	TotalTime += (stop_s - start_s) / double(CLOCKS_PER_SEC) * 1000;
	std::cout << "time: " << TotalTime << endl;
	


	// Don't forget to free memory allocated
	delete[] imageData;
	delete[] ImagePlusPadding;
	delete[] Filter;
	return 0;
}