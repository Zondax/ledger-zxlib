/*******************************************************************************
 *   (c) 2018 - 2024 Zondax AG
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 ********************************************************************************/
#include "base64.h"

#include <gmock/gmock.h>

#include <cstring>
#include <vector>

namespace {
constexpr char GUARD_BYTE = 0x5A;
constexpr size_t GUARD_LEN = 16;

// Encodes into a buffer followed by guard bytes, so a write past outlen is caught without a sanitizer
uint16_t encode_guarded(std::vector<char> &out, uint16_t outlen, const std::vector<uint8_t> &in) {
    out.assign(outlen + GUARD_LEN, GUARD_BYTE);
    const uint16_t written = base64_encode(out.data(), outlen, in.data(), static_cast<uint16_t>(in.size()));
    for (size_t i = outlen; i < out.size(); i++) {
        EXPECT_EQ(out[i], GUARD_BYTE) << "write past outlen=" << outlen << " for inlen=" << in.size();
        if (out[i] != GUARD_BYTE) break;
    }
    return written;
}

TEST(BASE64, basic_case) {
    char out[100];
    uint8_t data[] = {1, 3, 5, 7, 9, 11, 13, 15, 17, 19};

    base64_encode(out, sizeof(out), data, 0);
    EXPECT_STREQ(out, "");

    base64_encode(out, sizeof(out), data, 1);
    EXPECT_STREQ(out, "AQ==");

    base64_encode(out, sizeof(out), data, 2);
    EXPECT_STREQ(out, "AQM=");

    base64_encode(out, sizeof(out), data, 3);
    EXPECT_STREQ(out, "AQMF");

    base64_encode(out, sizeof(out), data, 4);
    EXPECT_STREQ(out, "AQMFBw==");

    base64_encode(out, sizeof(out), data, 5);
    EXPECT_STREQ(out, "AQMFBwk=");

    base64_encode(out, sizeof(out), data, 6);
    EXPECT_STREQ(out, "AQMFBwkL");

    base64_encode(out, sizeof(out), data, 7);
    EXPECT_STREQ(out, "AQMFBwkLDQ==");

    base64_encode(out, sizeof(out), data, 8);
    EXPECT_STREQ(out, "AQMFBwkLDQ8=");

    base64_encode(out, sizeof(out), data, 9);
    EXPECT_STREQ(out, "AQMFBwkLDQ8R");

    base64_encode(out, sizeof(out), data, 10);
    EXPECT_STREQ(out, "AQMFBwkLDQ8REw==");
}

TEST(BASE64, output_size_boundaries) {
    for (size_t inlen = 0; inlen <= 64; inlen++) {
        const std::vector<uint8_t> in(inlen, 0xFF);
        const uint16_t encoded_len = static_cast<uint16_t>((inlen + 2) / 3 * 4);
        std::vector<char> out;

        // Exact size, including the zero terminator
        EXPECT_EQ(encode_guarded(out, encoded_len + 1, in), encoded_len);
        EXPECT_EQ(strnlen(out.data(), out.size()), encoded_len);

        // Anything smaller is rejected and leaves the output zeroed
        for (uint16_t outlen = 0; outlen <= encoded_len; outlen++) {
            EXPECT_EQ(encode_guarded(out, outlen, in), 0);
            EXPECT_EQ(std::vector<char>(out.begin(), out.begin() + outlen), std::vector<char>(outlen, 0));
        }
    }
}

TEST(BASE64, large_inputs) {
    std::vector<char> out;

    // Largest input whose encoding fits in a uint16_t outlen: 65532 characters + terminator
    const std::vector<uint8_t> largest(49149, 0xFF);
    EXPECT_EQ(encode_guarded(out, 65533, largest), 65532);
    EXPECT_EQ(strnlen(out.data(), out.size()), 65532u);
    EXPECT_EQ(encode_guarded(out, 65532, largest), 0);

    // Required sizes above UINT16_MAX must be rejected, not wrapped to a small value
    for (const size_t inlen : {49150, 49152, 65535}) {
        const std::vector<uint8_t> in(inlen, 0xFF);
        EXPECT_EQ(encode_guarded(out, 16, in), 0);
        EXPECT_EQ(encode_guarded(out, UINT16_MAX, in), 0);
    }
}

TEST(BASE64, null_pointers) {
    const uint8_t in[] = {1, 2, 3};
    EXPECT_EQ(base64_encode(nullptr, 16, in, sizeof(in)), 0);

    // A rejected input leaves the output zeroed
    std::vector<char> out(16, GUARD_BYTE);
    EXPECT_EQ(base64_encode(out.data(), 16, nullptr, 3), 0);
    EXPECT_EQ(out, std::vector<char>(16, 0));

    // An empty input does not need a valid pointer
    out.assign(16, GUARD_BYTE);
    EXPECT_EQ(base64_encode(out.data(), 16, nullptr, 0), 0);
    EXPECT_STREQ(out.data(), "");
}
}  // namespace
