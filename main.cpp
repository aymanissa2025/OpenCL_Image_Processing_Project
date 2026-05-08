#include <CL/cl.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>
#include <chrono>

#pragma pack(push, 1)
struct BMPFileHeader {
    unsigned short bfType;
    unsigned int bfSize;
    unsigned short bfReserved1;
    unsigned short bfReserved2;
    unsigned int bfOffBits;
};

struct BMPInfoHeader {
    unsigned int biSize;
    int biWidth;
    int biHeight;
    unsigned short biPlanes;
    unsigned short biBitCount;
    unsigned int biCompression;
    unsigned int biSizeImage;
    int biXPelsPerMeter;
    int biYPelsPerMeter;
    unsigned int biClrUsed;
    unsigned int biClrImportant;
};
#pragma pack(pop)

bool readBMP(const char* filename, BMPFileHeader& fileHeader, BMPInfoHeader& infoHeader, std::vector<unsigned char>& data) {
    std::ifstream file(filename, std::ios::binary);

    if (!file) {
        std::cerr << "Error: Could not open input image.\n";
        return false;
    }

    file.read((char*)&fileHeader, sizeof(fileHeader));
    file.read((char*)&infoHeader, sizeof(infoHeader));

    if (fileHeader.bfType != 0x4D42) {
        std::cerr << "Error: File is not a BMP image.\n";
        return false;
    }

    if (infoHeader.biBitCount != 24) {
        std::cerr << "Error: Only 24-bit BMP images are supported.\n";
        return false;
    }

    int width = infoHeader.biWidth;
    int height = std::abs(infoHeader.biHeight);
    int rowStride = ((width * 3 + 3) / 4) * 4;
    int imageSize = rowStride * height;

    data.resize(imageSize);

    file.seekg(fileHeader.bfOffBits, std::ios::beg);
    file.read((char*)data.data(), imageSize);

    return true;
}

bool writeBMP(const char* filename, BMPFileHeader fileHeader, BMPInfoHeader infoHeader, const std::vector<unsigned char>& data) {
    std::ofstream file(filename, std::ios::binary);

    if (!file) {
        std::cerr << "Error: Could not create output image.\n";
        return false;
    }

    file.write((char*)&fileHeader, sizeof(fileHeader));
    file.write((char*)&infoHeader, sizeof(infoHeader));
    file.write((char*)data.data(), data.size());

    return true;
}

std::string readKernelFile(const char* filename) {
    std::ifstream file(filename);

    if (!file) {
        std::cerr << "Error: Could not open OpenCL kernel file.\n";
        return "";
    }

    return std::string(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    );
}

int main() {
    const char* inputPath = "images/input.bmp";
    const char* outputPath = "images/output_grayscale.bmp";

    BMPFileHeader fileHeader;
    BMPInfoHeader infoHeader;
    std::vector<unsigned char> inputImage;

    if (!readBMP(inputPath, fileHeader, infoHeader, inputImage)) {
        return 1;
    }

    int width = infoHeader.biWidth;
    int height = std::abs(infoHeader.biHeight);
    int rowStride = ((width * 3 + 3) / 4) * 4;
    int imageSize = rowStride * height;

    std::vector<unsigned char> outputImage(imageSize);

    std::cout << "Input image loaded successfully.\n";
    std::cout << "Width: " << width << "\n";
    std::cout << "Height: " << height << "\n";
    std::cout << "Image size: " << imageSize << " bytes\n";

    cl_int err;

    cl_platform_id platform;
    cl_device_id device;

    err = clGetPlatformIDs(1, &platform, NULL);
    if (err != CL_SUCCESS) {
        std::cerr << "Error: Could not get OpenCL platform.\n";
        return 1;
    }

    err = clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 1, &device, NULL);
    if (err != CL_SUCCESS) {
        std::cout << "GPU not found. Using CPU instead.\n";
        err = clGetDeviceIDs(platform, CL_DEVICE_TYPE_CPU, 1, &device, NULL);
        if (err != CL_SUCCESS) {
            std::cerr << "Error: Could not get OpenCL device.\n";
            return 1;
        }
    }

    cl_context context = clCreateContext(NULL, 1, &device, NULL, NULL, &err);
    cl_command_queue queue = clCreateCommandQueue(context, device, 0, &err);

    cl_mem inputBuffer = clCreateBuffer(
        context,
        CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
        imageSize,
        inputImage.data(),
        &err
    );

    cl_mem outputBuffer = clCreateBuffer(
        context,
        CL_MEM_WRITE_ONLY,
        imageSize,
        NULL,
        &err
    );

    std::string kernelSource = readKernelFile("grayscale.cl");
    const char* source = kernelSource.c_str();
    size_t sourceSize = kernelSource.size();

    cl_program program = clCreateProgramWithSource(
        context,
        1,
        &source,
        &sourceSize,
        &err
    );

    err = clBuildProgram(program, 1, &device, NULL, NULL, NULL);

    if (err != CL_SUCCESS) {
        std::cerr << "Error: Failed to build OpenCL program.\n";

        size_t logSize;
        clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, 0, NULL, &logSize);

        std::vector<char> buildLog(logSize);
        clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, logSize, buildLog.data(), NULL);

        std::cerr << buildLog.data() << "\n";
        return 1;
    }

    cl_kernel kernel = clCreateKernel(program, "grayscale_filter", &err);

    clSetKernelArg(kernel, 0, sizeof(cl_mem), &inputBuffer);
    clSetKernelArg(kernel, 1, sizeof(cl_mem), &outputBuffer);
    clSetKernelArg(kernel, 2, sizeof(int), &width);
    clSetKernelArg(kernel, 3, sizeof(int), &height);
    clSetKernelArg(kernel, 4, sizeof(int), &rowStride);

    size_t globalSize[2] = {
        (size_t)width,
        (size_t)height
    };

    auto start = std::chrono::high_resolution_clock::now();

    err = clEnqueueNDRangeKernel(
        queue,
        kernel,
        2,
        NULL,
        globalSize,
        NULL,
        0,
        NULL,
        NULL
    );

    clFinish(queue);

    auto end = std::chrono::high_resolution_clock::now();

    clEnqueueReadBuffer(
        queue,
        outputBuffer,
        CL_TRUE,
        0,
        imageSize,
        outputImage.data(),
        0,
        NULL,
        NULL
    );

    std::chrono::duration<double> duration = end - start;

    if (!writeBMP(outputPath, fileHeader, infoHeader, outputImage)) {
        return 1;
    }

    std::cout << "OpenCL grayscale filter completed successfully.\n";
    std::cout << "Output saved to: " << outputPath << "\n";
    std::cout << "Kernel execution time: " << duration.count() << " seconds\n";

    clReleaseMemObject(inputBuffer);
    clReleaseMemObject(outputBuffer);
    clReleaseKernel(kernel);
    clReleaseProgram(program);
    clReleaseCommandQueue(queue);
    clReleaseContext(context);

    return 0;
}