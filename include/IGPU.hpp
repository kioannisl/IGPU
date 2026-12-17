#pragma once

#include <string>
#include <webgpu/webgpu.h>
#include <functional>
#include <cassert>
#include <expected>
#include <variant>
#include <cstdint>
#include <memory>

#define sp std::shared_ptr
#define rc reinterpret_cast
#define sc static_cast

#define ON_UNEXPECTED(exp, res, f) do { if (!exp.has_value()) { f; }; res = exp.value(); } while(false);
#define ON_UNEXPECTED_NO_RES(exp, f) do { if (!exp.has_value()) { f; } } while (false);

#define PRINT_ERROR std::cerr << "[ERROR]"
#define PRINT_INFO std::cout << "[INFO]"

#define UNUSED(v) do { (void)v; } while(false);

struct fatPtr {
	uint8_t* data;
	size_t size;
};

enum class gpuErr {
	multipleSameIdx,
	invldEnum,
	readbackWithUniformNotPossible,
	bufferSizeBiggerThanReadBackSize,
	bufferSizeSmallerThanDataSize,
	failedToGetLimits,
	limitExceeded,
	invldShader
};

//bindGroupLayout
struct bindGroupLayoutEntry {
	uint32_t idx;
	uint64_t size;
	WGPUBufferBindingType type;
};

void bindGroupLayoutRelease(WGPUBindGroupLayout* v);

using bindGroupLayout = sp<WGPUBindGroupLayout>;
//pipelineLayout

void pipelineLayoutRelease(WGPUPipelineLayout* v);

using pipelineLayout = sp<WGPUPipelineLayout>;
//shader
struct shaderDesc {
	std::string_view src;
	std::string entryPoint;
	uint32_t x, y, z;
};

struct shaderImpl {
	WGPUShaderModule s;
	std::string eP;
	uint32_t x, y, z;
	bool valid = false;
};

void shaderImplRelease(shaderImpl* v);

using shader = sp<shaderImpl>;
//computePipeline

void computePipelineRelease(WGPUComputePipeline* v);

using computePipeline = sp<WGPUComputePipeline>;
//bindGroup

struct bindGroupEntry {
	uint32_t idx;
	uint64_t offset;
	WGPUBuffer buf;
};

void bindGroupRelease(WGPUBindGroup* v);

using bindGroup = sp<WGPUBindGroup>;
//buffer
enum class bufferType {
	uniform,
	storage,
};

struct bufferDesc {
	uint64_t size;
	bufferType type;
	fatPtr data, readBack;
	uint32_t idx;
};

struct bufferImpl {
	WGPUBuffer buf;
	fatPtr data, readBack;
	uint32_t idx;
	bindGroupEntry bGE;
	bindGroupLayoutEntry bGLE;
};

void bufferImplRelease(bufferImpl* v);

using buffer = sp<bufferImpl>;
//gpu

struct gpuCashe {
	bindGroupLayout bGL;
	pipelineLayout pL;
	computePipeline cP;
	bindGroup bG;
	bool valid = false;
};

struct gpuImpl {
	WGPUInstance instance;
	WGPUAdapter adapter;
	WGPUDevice device;
	WGPULimits limits;
	WGPUQueue queue;
	shader shader;
	gpuCashe cashe;
	std::vector<buffer> bufs;
};

void gpuImplRelease(gpuImpl* v);

using gpu = sp<gpuImpl>;

#define GPU_CALL [[nodiscard]]

GPU_CALL std::expected<computePipeline, gpuErr> createComputePipeline(gpu& g, pipelineLayout& pipeLayout);
GPU_CALL std::expected<bindGroupLayout, gpuErr> createBindGroupLayout(gpu& g, std::vector<bindGroupLayoutEntry>& entries);
GPU_CALL std::expected<pipelineLayout, gpuErr> createPipelineLayout(gpu& g, std::vector<bindGroupLayout>& bGLS);
GPU_CALL std::expected<shader, gpuErr> createShader(gpu& g, shaderDesc desc);
GPU_CALL std::expected<bindGroup, gpuErr> createBindGroup(gpu& g, std::vector<bindGroupEntry> entries, bindGroupLayout& layout);
GPU_CALL std::expected<buffer, gpuErr> createBuffer(gpu& g, bufferDesc desc);
GPU_CALL std::expected<gpu, gpuErr> createGPU();

GPU_CALL std::expected<std::monostate, gpuErr> bufferCreateBGEAndBGLE(bufferImpl& b, bindGroupEntry& bGE, bindGroupLayoutEntry& bGLE, uint32_t offset = 0);
int64_t getBufSize(buffer& b);
GPU_CALL int64_t getMaxStorageBufSize(gpu& g);
GPU_CALL std::expected<std::monostate, gpuErr> setShader(gpu& g, shader& s);
GPU_CALL std::expected<std::monostate, gpuErr> addBuffer(gpu& g, buffer& b);
void bufferSetData(buffer& b, fatPtr data);
void bufferSetReadBack(buffer& b, fatPtr rB);
void gpuClearBuffers(gpu& g);
GPU_CALL std::expected<std::monostate, gpuErr> execGPU(gpu& g, bool shader = true);
