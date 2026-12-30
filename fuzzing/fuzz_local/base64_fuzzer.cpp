#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <iostream>

extern "C" {
#include "base64.h"
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 2) {
        return 0;
    }

    // The first two bytes select the output size, the rest is the input to encode
    const size_t selector = (static_cast<size_t>(data[0]) << 8) | data[1];
    data += 2;
    size -= 2;

    // Limit input size to prevent overly large allocations
    const size_t max_input_size = 1024;
    const size_t input_size = size > max_input_size ? max_input_size : size;

    // Cover output buffers that are too small, exact, and one byte larger than needed
    const size_t required_size = ((input_size + 2) / 3) * 4 + 1;
    const size_t output_size = selector % (required_size + 2);
    char *output = new char[output_size];

    // Test base64_encode
    const uint16_t result =
        base64_encode(output, static_cast<uint16_t>(output_size), data, static_cast<uint16_t>(input_size));

    // Too small must be rejected, otherwise the full encoding must be written
    const size_t expected = output_size < required_size ? 0 : required_size - 1;
    if (result != expected) {
        abort();
    }

    delete[] output;

    return 0;
}
