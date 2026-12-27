#include "Application/Application.h"
#include <iostream>
#include <cstdlib>
#include <exception>

int main() {
	Application app;
	try {
		app.init();
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
