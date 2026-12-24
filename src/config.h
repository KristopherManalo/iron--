// config.h
#pragma once

#define APP_VERSION VK_MAKE_API_VERSION(0, 0, 1, 0)
#define FULLSCREEN_DISABLED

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
#endif
