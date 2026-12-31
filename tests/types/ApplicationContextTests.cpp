#include <gtest/gtest.h>

#include <types/ApplicationContext.h>
#include <GLFW/glfw3.h>
#include <array>

namespace TypeTests {
    class ApplicationContextTests: public ::testing::Test {
    protected:
        std::array<bool, GLFW_KEY_LAST + 1> rawKeys = { false };

        //UserInput userInput;
        ApplicationContext appCtxt = {
                .keys = rawKeys,
        };
    };

    TEST_F(ApplicationContextTests, testAccess) {
        for (size_t i = 0; i < GLFW_KEY_LAST + 1; ++i) {
            EXPECT_EQ(appCtxt.keys[i], false);
        }

        rawKeys[GLFW_KEY_1] = true;
        rawKeys[GLFW_KEY_0] = true;

        for (size_t i = 0; i < GLFW_KEY_LAST + 1; ++i) {
            if (i == GLFW_KEY_0 || i == GLFW_KEY_1) {
                EXPECT_EQ(appCtxt.keys[i], true);
            }
            else {
                EXPECT_EQ(appCtxt.keys[i], false);
            }
        }

        rawKeys[GLFW_KEY_1] = false;
        rawKeys[GLFW_KEY_0] = false;

        for (size_t i = 0; i < GLFW_KEY_LAST + 1; ++i) {
            EXPECT_EQ(appCtxt.keys[i], false);
        }
    }
}