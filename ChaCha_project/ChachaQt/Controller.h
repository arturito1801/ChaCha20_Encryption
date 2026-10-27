#pragma once
#include<string>
#include<Windows.h>
#include<cstdint>

using dllfun = void(*)(const uint8_t* in, uint8_t* out, size_t len,
	const uint8_t* key, const uint8_t* nonce, uint32_t counter);

class Controller
{
private:
	HMODULE module_cpp = nullptr;
	HMODULE module_asm = nullptr;
	dllfun fn_cpp = nullptr;
	dllfun fn_asm = nullptr;
public:
	Controller();
	~Controller();
	Controller(const Controller&) = delete;
	Controller(Controller&&) = delete;

	Controller& operator=(const Controller&) = delete;
	Controller& operator=(Controller&&) = delete;

};

