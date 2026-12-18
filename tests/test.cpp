#include <string>

#include <catch2/catch_test_macros.hpp>

#include "../include/IGPU.hpp"

#include <iostream>

#define C2_UNEXPECTED_HANDLER(exp) do {gpuErr err{}; exp.getError(err); PRINT_ERROR << #exp << " error value: " << sc<enumInt>(err) << "\n";REQUIRE(exp.isValue());} while(false)


TEST_CASE("Basic storage test", "[gpu_context]") {
	auto gExp = createGPU();
	gpu g;
	ON_UNEXPECTED(gExp, g, C2_UNEXPECTED_HANDLER(gExp))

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
	shader s;
	ON_UNEXPECTED(sExp, s, C2_UNEXPECTED_HANDLER(sExp))
		auto setShaderExp = setShader(g, s);

	ON_UNEXPECTED_NO_RES(setShaderExp, C2_UNEXPECTED_HANDLER(setShaderExp));
	std::array<uint32_t, 1> inpt{ 1 };
	std::array<uint32_t, 1> otpt{ 0 };
	bufferDesc bDesc{};
	bDesc.data = { rc<uint8_t*>(inpt.data()), inpt.size() * sizeof(uint32_t) };
	bDesc.readBack = { rc<uint8_t*>(otpt.data()), otpt.size() * sizeof(uint32_t) };
	bDesc.size = inpt.size() * sizeof(uint32_t);
	bDesc.idx = 0;
	bDesc.type = bufferType::storage;
	auto bExp = createBuffer(g, bDesc);
	buffer b;
	ON_UNEXPECTED(bExp, b, C2_UNEXPECTED_HANDLER(bExp));
	auto addBufferExp = addBuffer(g, b);

	ON_UNEXPECTED_NO_RES(addBufferExp, C2_UNEXPECTED_HANDLER(addBufferExp));
	auto execGpuExp = execGPU(g);
	ON_UNEXPECTED_NO_RES(execGpuExp, C2_UNEXPECTED_HANDLER(execGpuExp));
	REQUIRE(otpt[0] == 100);
}

TEST_CASE("Basic uniform test", "[gpu_context]") {
	auto gExp = createGPU();
	gpu g;
	ON_UNEXPECTED(gExp, g, C2_UNEXPECTED_HANDLER(gExp));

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
	ON_UNEXPECTED(sExp, s, C2_UNEXPECTED_HANDLER(sExp));
	auto setShaderExp = setShader(g, s);
	ON_UNEXPECTED_NO_RES(setShaderExp, C2_UNEXPECTED_HANDLER(setShaderExp))
		bufferDesc uBDesc{};
	uBDesc.size = sizeof(int32_t);
	uBDesc.idx = 0;
	uBDesc.type = bufferType::uniform;
	auto uBExp = createBuffer(g, uBDesc);
	buffer uB;
	ON_UNEXPECTED(uBExp, uB, C2_UNEXPECTED_HANDLER(uBExp));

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
	ON_UNEXPECTED(sBExp, sB, C2_UNEXPECTED_HANDLER(sBExp));

	uint32_t size = otpt.size();
	bufferDesc sizeBDesc{};
	sizeBDesc.data = { rc<uint8_t*>(&size), sizeof(uint32_t) };
	sizeBDesc.size = sizeof(uint32_t);
	sizeBDesc.idx = 2;
	sizeBDesc.type = bufferType::uniform;
	auto sizeBExp = createBuffer(g, sizeBDesc);
	buffer sizeB;
	ON_UNEXPECTED(sizeBExp, sizeB, C2_UNEXPECTED_HANDLER(sizeBExp));

	auto addUniformBufferExp = addBuffer(g, uB);
	ON_UNEXPECTED_NO_RES(addUniformBufferExp, C2_UNEXPECTED_HANDLER(addUniformBufferExp));

	auto addStorageBufferExp = addBuffer(g, sB);
	ON_UNEXPECTED_NO_RES(addStorageBufferExp, C2_UNEXPECTED_HANDLER(addStorageBufferExp));

	auto addSizeBufferExp = addBuffer(g, sizeB);
	ON_UNEXPECTED_NO_RES(addSizeBufferExp, C2_UNEXPECTED_HANDLER(addSizeBufferExp));

	for (int32_t num = 1; num <= 100; num++) {
		bufferSetData(uB, { rc<uint8_t*>(&num) , sizeof(num) });

		auto execGPUExp = execGPU(g);
		ON_UNEXPECTED_NO_RES(execGPUExp, C2_UNEXPECTED_HANDLER(execGPUExp));

		for (size_t i = 0; i < otpt.size(); i++) {
			REQUIRE(otpt[i] == -num);
		}
	}
}