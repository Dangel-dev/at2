#include <gtest/gtest.h>
#include "regexDFA/Regex.h"

TEST(RegexDFATest, InitializationStub) {
    regexDFA::Regex r;
    EXPECT_FALSE(r.search("test"));
}
