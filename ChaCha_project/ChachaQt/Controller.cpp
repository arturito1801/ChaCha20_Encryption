#include "Controller.h"

Controller::~Controller() {
	if (module_asm) {
		FreeLibrary(module_asm);
	}
	if (module_cpp) {
		FreeLibrary(module_cpp);
	}
}

Controller::Controller() {
	module_asm = LoadLibraryA("chacha_asm.dll");
	module_cpp = LoadLibraryA("chacha_cpp.dll");
	fn_cpp = reinterpret_cast<dllfun>(GetProcAddress(module_cpp, "chacha20_xor"));
	fn_asm = reinterpret_cast<dllfun>(GetProcAddress(module_asm, "chacha20_xor"));
}
