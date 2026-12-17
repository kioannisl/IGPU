#include <string>

#include <catch2/catch_test_macros.hpp>

#include "../include/IGPU.hpp"

#include <iostream>

TEST_CASE("Basic storage test", "[gpu_context]") {
	auto gExp = createGPU();
	/*
	if (!gExp.has_value()) {
		std::cout << "gExp error value: " << std::to_underlying(gExp.error()) << "\n";
	}
	REQUIRE(gExp.has_value());
	gpu g = gExp.value();
	*/
	gpu g;
	ON_UNEXPECTED(gExp, g, std::cout << "gExp error value: " << std::to_underlying(gExp.error()) << "\n"; REQUIRE(gExp.has_value());)
	shaderDesc sDesc{};
	sDesc.x = 1;
	sDesc.y = 1;
	sDesc.z = 1;
	sDesc.entryPoint = "main";
	sDesc.src = R""""(
		@group(0) @binding(0)
		var<storage, read_write> v : array<u32>;

		@compute @workgroup_size(1)
		fn main(@builtin(global_invocation_id) gid : vec3u) {
			v[gid.x] = v[gid.x] * 100;
		}
	)"""";
	auto sExp = createShader(g, sDesc);
	/*
	if (!sExp.has_value()) {
		std::cout << "sExp error value: " << std::to_underlying(sExp.error()) << "\n";
	}
	REQUIRE(sExp.has_value());
	shader s = sExp.value();
	*/
	shader s;
	ON_UNEXPECTED(sExp, s, std::cout << "sExp error value: " << std::to_underlying(sExp.error()) << "\n"; REQUIRE(sExp.has_value());)
		auto setShaderExp = setShader(g, s);
	/*if (!setShaderExp.has_value()) {
		std::cout << "setShader error value: " << std::to_underlying(setShaderExp.error()) << "\n";
	}
	REQUIRE(setShaderExp.has_value());
	*/
	ON_UNEXPECTED_NO_RES(setShaderExp, std::cout << "setShader error value: " << std::to_underlying(setShaderExp.error()) << "\n"; REQUIRE(setShaderExp.has_value());)
		std::array<uint32_t, 1> inpt{ 1 };
	std::array<uint32_t, 1> otpt{ 0 };
	bufferDesc bDesc{};
	bDesc.data = { rc<uint8_t*>(inpt.data()), inpt.size() * sizeof(uint32_t) };
	bDesc.readBack = { rc<uint8_t*>(otpt.data()), otpt.size() * sizeof(uint32_t) };
	bDesc.size = inpt.size() * sizeof(uint32_t);
	bDesc.idx = 0;
	bDesc.type = bufferType::storage;
	auto bExp = createBuffer(g, bDesc);
	/*
	if (!bExp.has_value()) {
		std::cout << "bExp error value: " << std::to_underlying(bExp.error()) << "\n";
	}
	REQUIRE(bExp.has_value());
	buffer b = bExp.value();
	*/
	buffer b;
	ON_UNEXPECTED(bExp, b, std::cout << "bExp error value: " << std::to_underlying(bExp.error()) << "\n"; REQUIRE(bExp.has_value());)
		auto addBufferExp = addBuffer(g, b);
	/*
	if (!addBufferExp.has_value()) {
		std::cout << "addBuffer error value: " << std::to_underlying(addBufferExp.error()) << "\n";
	}
	REQUIRE(addBufferExp.has_value());
	*/
	ON_UNEXPECTED_NO_RES(addBufferExp, std::cout << "addBuffer error value: " << std::to_underlying(addBufferExp.error()) << "\n"; REQUIRE(addBufferExp.has_value());)
		auto execGpuExp = execGPU(g);
	/*
	if (!execGpuExp.has_value()) {
		std::cout << "execGpu error value: " << std::to_underlying(execGpuExp.error()) << "\n";
	}*/
	ON_UNEXPECTED_NO_RES(execGpuExp, std::cout << "execGpu error value: " << std::to_underlying(execGpuExp.error()) << "\n"; REQUIRE(execGpuExp.has_value());)
		REQUIRE(otpt[0] == 100);
}

TEST_CASE("Basic uniform test", "[gpu_context]") {
	auto gExp = createGPU();
	gpu g;
	ON_UNEXPECTED(gExp, g, std::cout << "gExp error value: " << std::to_underlying(gExp.error()) << "\n"; REQUIRE(gExp.has_value());)

		shaderDesc sDesc{};
	sDesc.x = 1;
	sDesc.y = 1;
	sDesc.z = 1;
	sDesc.entryPoint = "main";
	sDesc.src = R""""(
		@group(0) @binding(0) var<uniform> v : i32;
		@group(0) @binding(1) var<storage, read_write> o : array<i32>;
		@group(0) @binding(2) var<uniform> s : u32;

		@compute @workgroup_size(1)
		fn main(@builtin(global_invocation_id) gid : vec3u) {
			for (var i: u32 = 0; i < s; i++) { 
				o[i] = -v;
			}
		}
		)"""";
	auto sExp = createShader(g, sDesc);
	shader s;
	ON_UNEXPECTED(sExp, s, std::cout << "sExp error value: " << std::to_underlying(sExp.error()) << "\n"; REQUIRE(sExp.has_value());)
		auto setShaderExp = setShader(g, s);
	ON_UNEXPECTED_NO_RES(setShaderExp, std::cout << "setShader error value: " << std::to_underlying(setShaderExp.error()) << "\n"; REQUIRE(setShaderExp.has_value());)
		bufferDesc uBDesc{};
	uBDesc.size = sizeof(int32_t);
	uBDesc.idx = 0;
	uBDesc.type = bufferType::uniform;
	auto uBExp = createBuffer(g, uBDesc);
	buffer uB;
	ON_UNEXPECTED(uBExp, uB, std::cout << "uBExp error value: " << std::to_underlying(uBExp.error()) << "\n"; REQUIRE(uBExp.has_value());)

		std::array<int32_t, 1000> otpt{};
	for (size_t i = 0; i < otpt.size(); i++) {
		otpt[i] = 0;
	}
	bufferDesc sBDesc{};
	sBDesc.readBack = { rc<uint8_t*>(otpt.data()), otpt.size() * sizeof(int32_t) };
	sBDesc.size = sizeof(int32_t) * otpt.size();
	sBDesc.idx = 1;
	sBDesc.type = bufferType::storage;
	auto sBExp = createBuffer(g, sBDesc);
	buffer sB;
	ON_UNEXPECTED(sBExp, sB, std::cout << "uBExp error value: " << std::to_underlying(sBExp.error()) << "\n"; REQUIRE(sBExp.has_value());)

		uint32_t size = otpt.size();
	bufferDesc sizeBDesc{};
	sizeBDesc.data = { rc<uint8_t*>(&size), sizeof(uint32_t) };
	sizeBDesc.size = sizeof(uint32_t);
	sizeBDesc.idx = 2;
	sizeBDesc.type = bufferType::uniform;
	auto sizeBExp = createBuffer(g, sizeBDesc);
	buffer sizeB;
	ON_UNEXPECTED(sizeBExp, sizeB, std::cout << "sizeBExp error value: " << std::to_underlying(sizeBExp.error()) << "\n"; REQUIRE(sizeBExp.has_value());)

		auto addUniformBufferExp = addBuffer(g, uB);
	ON_UNEXPECTED_NO_RES(addUniformBufferExp, std::cout << "addUniformBuffer error value: " << std::to_underlying(addUniformBufferExp.error()) << "\n"; REQUIRE(addUniformBufferExp.has_value());)

		auto addStorageBufferExp = addBuffer(g, sB);
	ON_UNEXPECTED_NO_RES(addStorageBufferExp, std::cout << "addStorageBuffer error value: " << std::to_underlying(addStorageBufferExp.error()) << "\n"; REQUIRE(addStorageBufferExp.has_value());)

		auto addSizeBufferExp = addBuffer(g, sizeB);
	ON_UNEXPECTED_NO_RES(addSizeBufferExp, std::cout << "addSizeBuffer error value: " << std::to_underlying(addSizeBufferExp.error()) << "\n"; REQUIRE(addSizeBufferExp.has_value());)


		for (int32_t num = 1; num <= 100; num++) {
			bufferSetData(uB, { rc<uint8_t*>(&num) , sizeof(num) });

			auto execGPUExp = execGPU(g);
			ON_UNEXPECTED_NO_RES(execGPUExp, std::cout << "execGpu error value: " << std::to_underlying(execGPUExp.error()) << "\n"; REQUIRE(execGPUExp.has_value());)

				for (size_t i = 0; i < otpt.size(); i++) {
					REQUIRE(otpt[i] == -num);
				}
		}
}