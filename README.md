# OpenCL Image Processing Project

## Project Description

This project is a C++ image processing application that uses OpenCL to convert a colored BMP image into a grayscale image.

The application reads an input image, sends its pixel data to an OpenCL kernel, processes each pixel in parallel, and saves the final grayscale image as an output BMP file.

## Image Processing Operation

The image processing operation used in this project is grayscale conversion.

Each pixel contains three color channels:

- Red
- Green
- Blue

The grayscale value is calculated using the standard luminosity formula:

gray = 0.299 * red + 0.587 * green + 0.114 * blue

The same gray value is then assigned to the red, green, and blue channels.

## Why OpenCL?

OpenCL is used because image processing is highly parallel. Each pixel can be processed independently from the others.

Instead of processing pixels one by one only on the CPU, OpenCL allows many pixels to be processed at the same time using a GPU or CPU device.

## Project Files

- `main.cpp`: The main C++ application. It loads the BMP image, initializes OpenCL, runs the kernel, and saves the output image.
- `grayscale.cl`: The OpenCL kernel file. It contains the parallel grayscale conversion code.
- `images/input.bmp`: The original input image.
- `images/output_grayscale.bmp`: The processed grayscale output image.
- `README.md`: Project explanation and instructions.

## How to Compile

The project was compiled using the x64 Native Tools Command Prompt for Visual Studio.

Compile command:

```cmd
cl /EHsc /I"C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.2\include" main.cpp /link /LIBPATH:"C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.2\lib\x64" OpenCL.lib