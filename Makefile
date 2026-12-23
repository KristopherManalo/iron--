ifeq ($(OS),WINDOWS_NT)
	DEBUG_PRESET := win-x64-debug
	RELEASE_PRESET := win-x64-release
	IGNORE_ERR := || exit /b 0
else
	DEBUG_PRESET := linux-debug
	RELEASE_PRESET := linux-release
	IGNORE_ERR := || true
endif

.PHONY: all debug release clean

all:
	release

release:
	cmake --preset $(RELEASE_PRESET)
	cmake --build --preset $(RELEASE_PRESET)

debug:
	cmake --preset $(DEBUG_PRESET)
	cmake --build --preset $(DEBUG_PRESET)

clean:
	cmake --build --preset $(DEBUG_PRESET) --target clean $(IGNORE_ERR)
	cmake --build --preset $(RELEASE_PRESET) --target clean $(IGNORE_ERR)
