// config.h
#pragma once
#include <vulkan/vulkan_core.h>

#define APP_VERSION VK_MAKE_API_VERSION(0, 0, 1, 0)
#define FULLSCREEN_DISABLED

//#define INCLUDE_LEGACY_TRIANGLE

//#define DISABLE_SPRITE_RENDERER

// Forces present mode to be UNCAPPED if supported
// else forces MAILBOX
#define PRESENT_MODE_UNCAPPED
// if neither present, return to FIFO

#define IN_TITLE_SHOW_FPS

#define TEST_ALPHABET

/**
* DO NOT MODIFY BELOW
* Sets release build flags
*/
#ifdef NDEBUG
// Restores present mode selection logic to default
#undef PRESENT_MODE_UNCAPPED
// Turns off showing fps in title
#undef IN_TITLE_SHOW_FPS
#undef INCLUDE_LEGACY_TRIANGLE
#endif
