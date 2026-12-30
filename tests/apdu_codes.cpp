/*******************************************************************************
 *   (c) 2026 Zondax AG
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

#include "apdu_codes.h"

#include "gmock/gmock.h"

TEST(APDU_CODES, set_code) {
    uint8_t buffer[8] = {0};

    set_code(buffer, 0, APDU_CODE_OK);
    ASSERT_THAT(buffer[0], testing::Eq(0x90));
    ASSERT_THAT(buffer[1], testing::Eq(0x00));

    set_code(buffer, 4, APDU_CODE_SIGN_VERIFY_ERROR);
    ASSERT_THAT(buffer[4], testing::Eq(0x6F));
    ASSERT_THAT(buffer[5], testing::Eq(0x01));
}

// A reply longer than 255 bytes: the offset must not wrap around
TEST(APDU_CODES, set_code_after_long_reply) {
    uint8_t buffer[400] = {0};

    set_code(buffer, 384, APDU_CODE_SIGN_VERIFY_ERROR);
    ASSERT_THAT(buffer[384], testing::Eq(0x6F));
    ASSERT_THAT(buffer[385], testing::Eq(0x01));

    // 384 as a uint8_t is 128
    ASSERT_THAT(buffer[128], testing::Eq(0x00));
    ASSERT_THAT(buffer[129], testing::Eq(0x00));
}
