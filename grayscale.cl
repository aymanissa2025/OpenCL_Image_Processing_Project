__kernel void grayscale_filter(
    __global const unsigned char* input,
    __global unsigned char* output,
    const int width,
    const int height,
    const int rowStride
)
{
    int x = get_global_id(0);
    int y = get_global_id(1);

    if (x < width && y < height)
    {
        int index = y * rowStride + x * 3;

        unsigned char blue  = input[index + 0];
        unsigned char green = input[index + 1];
        unsigned char red   = input[index + 2];

        unsigned char gray = (unsigned char)(0.299f * red + 0.587f * green + 0.114f * blue);

        output[index + 0] = gray;
        output[index + 1] = gray;
        output[index + 2] = gray;
    }
}