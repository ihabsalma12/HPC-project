#include <iostream>
#include <math.h>
#include <stdlib.h>
#include<string.h>
#include<msclr\marshal_cppstd.h>
#include<mpi.h>
#include <ctime>// include this header 
#pragma once

#using <mscorlib.dll>
#using <System.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>
using namespace std;
using namespace msclr::interop;



int* Pad(int* img, int w, int h)
{
	int WidthPlusPadding = w + 2, HeightPlusPadding = h + 2;
	long long SizeAfterPadding = WidthPlusPadding * HeightPlusPadding;
	int* ImageAfterPadding = new int[SizeAfterPadding]();
	for (int i = 0; i < h; i++)
	{
		for (int j = 0; j < w; j++)
		{
			ImageAfterPadding[(i + 1) * WidthPlusPadding + j + 1] = img[i * w + j];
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

void createImage(int* image, int width, int height, int index)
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
	MyNewImage.Save("..//Data//Output//Experiment" + index + ".png");
	cout << "result Image Saved " << index << endl;
}


int main()
{


	

	




	int ImageWidth = 4, ImageHeight = 4;

	int start_s, stop_s, TotalTime = 0;

	

	System::String^ imagePath;
	std::string img;
	img = "..//Data//Input//test2.png"; // lena image. change this to change input.

	imagePath = marshal_as<System::String^>(img);
	int* imageData = inputImage(&ImageWidth, &ImageHeight, imagePath);

	//createImage(imageData, 512, 512, 2015);

	start_s = clock();


	int imageSize = ImageWidth * ImageHeight;


	MPI_Init(NULL, NULL);
	int world_rank;
	int world_size;
	MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
	MPI_Comm_size(MPI_COMM_WORLD, &world_size);
	MPI_Status status;
	
	// message IDS for each send receive communication 
	const int Start_Index_ID = 1;
	const int Row_Splits_ID = 2;
	const int Image_Split_ID = 3;
	const int Image_Width_ID = 4;
	const int Image_Height_ID = 5;
	const int Partiton_Size_ID = 6;
	const int Partial_Result_ID = 7;
	const int Fianl_Process_ID = 8;
	const int Final_Process_Split_Size_ID = 9;
	const int Image_Split_Size_ID = 10;
	const int Final_Send_ID = 11;


	int Filter[9] = { 0,-1,0,-1,4,-1,0,-1,0 };  // high pass filter 
	//int Filter[9] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };  // test filter 

	MPI_Bcast(&Filter, 9, MPI_INT, 0, MPI_COMM_WORLD); 
	// root process 0 broadcasting the kernel to all other processes 
	// since the filter has 9 elements the count is 9 if we are to make a dynamic kernel this value 
	// will need to be dynamic as well

	int* ImagePlusPadding;  // next we will add padding to the image 
	
	int WidthPlusPadding = ImageWidth + 2; // +2  because our kerenl is 3*3 if for example 5*5 then +4 etc. 
	int HeightPlusPadding = ImageHeight + 2; // so if it were to be a dynamic kerenl we will need to calculate the padding value
	int padded_image_size = WidthPlusPadding * HeightPlusPadding;


	ImagePlusPadding = Pad(imageData, ImageWidth, ImageHeight);

	//createImage(ImagePlusPadding, WidthPlusPadding, HeightPlusPadding, 2024);

	int start_idx;
	int Image_Split_Size;
	int* Image_Split;
	int start_index = 0;
	int SplitsRows = 0;

	
	
	//next we will send the image input data to the the processes

	if (world_rank == 0) // if master process
	{
		
		for (int i = 1; i < world_size; i++)
		{
			SplitsRows = HeightPlusPadding / (world_size - 1);
			// we divide the total number of rows after padding over the total number of processes - 1 (i.e. excluding the root process)
			// we obtain a disection of the input into x processes, i.e. Y vertical image splits were
			// each split is x image rows and we have Y splits based on Y processes e.g. X = 32 , Y = 16, image = 512 *512 
			start_index = (i - 1) * (WidthPlusPadding * SplitsRows);

			// the starting index = width in terms of image pixels + padding multiplied by the x rows of a split 
			// at i = 1 , the start index is zero since i.e. the first pixel top left
			// at i = 2, the the satrting index is the start of the next image split and so on so forth

			if (i != 1) {

				// at i not equal 1 the start index will be decrmented by an entire row of pixels
				// as we go back to pick up the extra pixels needed for the padding 
				// this will only be the case for the second to before last splits 
				start_index -= WidthPlusPadding;
				SplitsRows += 2; // the splits should have two extra rows up and below for padding 
				Image_Split_Size = WidthPlusPadding * (SplitsRows);
				// this is the size of each split e.g.  X * 512 = 32 * 512  for 16 splits 

			} else if (i == 1) { 

				// notice no decrementing since no pixels before index 0
				// for first split
				// we only pick up one such padding pixels as the other is already in the padded image
				SplitsRows += 1;
				// therfore we increment the splits row  by one to account for the extra upper or lower padding respectively
				Image_Split_Size = WidthPlusPadding * (SplitsRows); // the size of a split including padding
				// notice size will dictate the mpi count and hence how many extra rows we take for padding 

			} else if (i == (world_size - 1)) {
				
				// the start index will be decrmented by an entire row of pixels
				// as we go back to pick up the extra pixels needed for the padding 
			
				start_index -= WidthPlusPadding;
				// for the last split
				// we only pick up one such padding pixels as the other is already in the padded image
				SplitsRows += 1;
				// therfore we increment the splits row  by one to account for the extra upper or lower padding respectively
				Image_Split_Size = WidthPlusPadding * (SplitsRows); // the size of a split including padding
				// notice size will dictate the mpi count and hence how many extra rows we take for padding 
			

			}
			

			// we scatter the data across the processes, were we send data of each split by looping 
			// for each process starting from process 1 to process world_size - 1 
			// we send image height width each split rows, the total size of an image peice 
			// and the data were the size of the data is the image peice size and starting from its starting index
			
			//createImage(ImagePlusPadding, WidthPlusPadding, HeightPlusPadding, 2027);

			MPI_Send(&ImageHeight, 1, MPI_INT, i, Image_Height_ID, MPI_COMM_WORLD);
			MPI_Send(&ImageWidth, 1, MPI_INT, i, Image_Width_ID, MPI_COMM_WORLD);
			MPI_Send(&SplitsRows, 1, MPI_INT, i, Row_Splits_ID, MPI_COMM_WORLD);
			MPI_Send(&Image_Split_Size, 1, MPI_INT, i, Image_Split_Size_ID, MPI_COMM_WORLD);
			MPI_Send(&ImagePlusPadding[start_index], Image_Split_Size, MPI_INT, i, Image_Split_ID, MPI_COMM_WORLD);
			
			//  i will represent the process number in the send parameters


		}
	}
	else if (world_rank == 1 || world_rank == world_size - 1) { // if first or last slave process

		// we differentiate between the first and last process and the inner proceess becasue of the padding difference 
		int ImageSplitWidth = 0, ImageSplitHeight = 0;

		// we receive all information about either split including the data which we store in an array

		MPI_Recv(&ImageSplitHeight, 1, MPI_INT, 0, Image_Height_ID, MPI_COMM_WORLD, &status);
		MPI_Recv(&ImageSplitWidth, 1, MPI_INT, 0, Image_Width_ID, MPI_COMM_WORLD, &status);
		MPI_Recv(&SplitsRows, 1, MPI_INT, 0, Row_Splits_ID, MPI_COMM_WORLD, &status);
		MPI_Recv(&Image_Split_Size, 1, MPI_INT, 0, Image_Split_Size_ID, MPI_COMM_WORLD, &status);

		Image_Split = new int[Image_Split_Size];
		MPI_Recv(Image_Split, Image_Split_Size, MPI_INT, 0, Image_Split_ID, MPI_COMM_WORLD, &status);
		
	
		
		// adding padding to account for the padded size after split, since we received size without padding
		int WidthPlusPadding2 = ImageSplitWidth + 2;
		int HeightPlusPadding2 = ImageSplitHeight + 2;

		

		int PartitionSize = Image_Split_Size - (2 * ImageSplitWidth) - (2 * SplitsRows);

		// the size of the partial results of convolving each split is the split minus all padding 

		int* SplitResultsA = new int[PartitionSize]; // array were we store result of convolving on the split
		int Result_CounterA = 0;
		int Convolution_Index = 0; // the convolution index which centers a filter and moves it
		for (int i = 0; i < (SplitsRows * WidthPlusPadding2) - (2 * WidthPlusPadding2); i++)
		{
			if (Convolution_Index == ImageSplitWidth) // once reached the maximum width, start again
			{
				i++; // incrementing the row 
				Convolution_Index = 0; // starting from the begining of the row again
				continue; 
			}

			// convolution simply weighted sum multiplication between filter and input split no much clarification needed

			int result = (Image_Split[i] * Filter[0]) + (Image_Split[i + 1] * Filter[1]) + (Image_Split[i + 2] * Filter[2]) +
				         (Image_Split[i + WidthPlusPadding2] * Filter[3]) + (Image_Split[i + WidthPlusPadding2 + 1] * Filter[4]) + (Image_Split[i + WidthPlusPadding2 + 2] * Filter[5]) +
				         (Image_Split[i + (2 * WidthPlusPadding2)] * Filter[6]) + (Image_Split[i + (2 * WidthPlusPadding2) + 1] * Filter[7]) + (Image_Split[i + (2 * WidthPlusPadding2) + 2] * Filter[8]);

			SplitResultsA[Result_CounterA] = result;


			// we add each convoultion result in the array and then move the filter and repeat 
			Result_CounterA++; // incrementing the index of the splits results array 
			Convolution_Index++; // incrementing the convolution index to move the filter  
		}

		// sending each split result for later aggregation 
		MPI_Send(&PartitionSize, 1, MPI_INT, 0, Partiton_Size_ID, MPI_COMM_WORLD); 
		MPI_Send(SplitResultsA, PartitionSize, MPI_INT, 0, Final_Send_ID, MPI_COMM_WORLD);

	
	}
	else { // if between first and last slave process same as before only difference is the convolution part since padding is different
		
		// we got an extra row of padding received  
	
		int ImageSplitWidth2 = 0, ImageSplitHeight2 = 0;

		MPI_Recv(&ImageSplitHeight2, 1, MPI_INT, 0, Image_Height_ID, MPI_COMM_WORLD, &status);
		MPI_Recv(&ImageSplitWidth2, 1, MPI_INT, 0, Image_Width_ID, MPI_COMM_WORLD, &status);
		MPI_Recv(&SplitsRows, 1, MPI_INT, 0, Row_Splits_ID, MPI_COMM_WORLD, &status);
		MPI_Recv(&Image_Split_Size, 1, MPI_INT, 0, Image_Split_Size_ID, MPI_COMM_WORLD, &status);
		int* Image_Split2 = new int[Image_Split_Size];
		MPI_Recv(Image_Split2, Image_Split_Size, MPI_INT, 0, Image_Split_ID, MPI_COMM_WORLD, &status);

		int WidthPlusPadding3 = ImageSplitWidth2 + 2;
		int HeightPlusPadding3 = ImageSplitHeight2 + 2;

		int PartitionSize2 = Image_Split_Size - (2 * ImageSplitWidth2) - (2 * SplitsRows);

		int* SplitResultsB = new int[PartitionSize2];
		int Result_CounterB = 0;
		int Convolution_Index2 = 0;

		for (int i = 0; i < (SplitsRows * WidthPlusPadding3) - (2 * WidthPlusPadding3); i++)
		{
			if (Convolution_Index2 == ImageSplitWidth2)
			{
				i++;
				Convolution_Index2 = 0;
				continue;
			}

			int result = (Image_Split2[i] * Filter[0]) + (Image_Split2[i + 1] * Filter[1]) + (Image_Split2[i + 2] * Filter[2]) +
				         (Image_Split2[i + WidthPlusPadding3] * Filter[3]) + (Image_Split2[i + WidthPlusPadding3 + 1] * Filter[4]) + (Image_Split2[i + WidthPlusPadding3 + 2] * Filter[5]) +
				         (Image_Split2[i + (2 * WidthPlusPadding3)] * Filter[6]) + (Image_Split2[i + (2 * WidthPlusPadding3) + 1] * Filter[7]) + (Image_Split2[i + (2 * WidthPlusPadding3) + 2] * Filter[8]);

			SplitResultsB[Result_CounterB] = result;
			Result_CounterB++;
			Convolution_Index2++;
		}
		

		MPI_Send(&PartitionSize2, 1, MPI_INT, 0, Partiton_Size_ID, MPI_COMM_WORLD);
		MPI_Send(SplitResultsB, PartitionSize2, MPI_INT, 0, Final_Send_ID, MPI_COMM_WORLD);

		

	}

	if (world_rank == 0) { // now final aggragation of all split results 
		
		int* Partition;
		int* Aggregated_Result = new int[10000 * 10000];
		int counter = 0;
		int Split_Size_Final;

		for (int i = 1; i < world_size; i++) // looping through each processes results
		{
			Split_Size_Final = 0;
			MPI_Recv(&Split_Size_Final, 1, MPI_INT, i, Partiton_Size_ID, MPI_COMM_WORLD, &status);
			
			Partition = new int[Split_Size_Final];

			MPI_Recv(Partition, Split_Size_Final, MPI_INT, i, Final_Send_ID, MPI_COMM_WORLD, &status);

			for (int j = 0; j < Split_Size_Final; j++)
			{
				Aggregated_Result[counter] = Partition[j]; // aggregating all split results, split by split
				counter++;
			}
		}
		
		stop_s = clock();
		TotalTime += (stop_s - start_s) / double(CLOCKS_PER_SEC) * 1000;
		createImage(Aggregated_Result, ImageWidth, ImageHeight, 455);
		cout << "time: " << TotalTime << endl;
	}


	MPI_Finalize();

	return 0;
}