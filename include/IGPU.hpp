#pragma once

#include <string>
#include <webgpu/webgpu.h>
#include <functional>
#include <cassert>
#include <expected>
#include <variant>
#include <cstdint>
#include <memory>

#define rc reinterpret_cast
#define sc static_cast
//#define sp std::shared_ptr
template<typename t> using sp = std::shared_ptr<t>;

#define ON_UNEXPECTED(exp, res, f) do { if (exp.isError()) { f; }; exp.getValue(res); } while(false);
#define ON_UNEXPECTED_NO_RES(exp, f) do { if (exp.isError()) { f; } } while (false);

#define PRINT_ERROR std::cerr << "[ERROR]"
#define PRINT_INFO std::cout << "[INFO]"

#define UNUSED(v) do { (void)v; } while(false);

struct fatPtr {
	uint8_t* data;
	size_t size;
};

using enumInt = uint32_t;

enum class gpuErr : enumInt {
	noErr,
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

template<typename t, typename e>
class gpuExpected {
private:
	std::variant<t, e> val;
	bool isErrorV;

	template<typename t, typename e> friend
	gpuExpected<t, e> createExpected(t v);

	template<typename t, typename e> friend
	gpuExpected<t, e> createUnexpected(e v);

	gpuExpected(t t) {
		this->isErrorV = false;
		this->val = t;
	}

	gpuExpected(e e) {
		this->isErrorV = true;
		this->val = e;
	}
public:
	bool isError() {
		return this->isErrorV;
	};
	bool isValue() {
		return !this->isErrorV;
	};
	bool getValue(t& v) {
		if (!this->isError()) v = std::get<t>(this->val);
		return this->isError();
	}
	bool getError(e& v) {
		if (this->isError()) v = std::get<e>(this->val);
		return this->isError();
	}
};

template<typename t, typename e>
gpuExpected<t, e> createExpected(t v);

template<typename t, typename e>
gpuExpected<t, e> createUnexpected(t v);

#define EXPECTED_TYPE gpuExpected

GPU_CALL EXPECTED_TYPE<computePipeline, gpuErr> createComputePipeline(gpu& g, pipelineLayout& pipeLayout);
GPU_CALL EXPECTED_TYPE<bindGroupLayout, gpuErr> createBindGroupLayout(gpu& g, std::vector<bindGroupLayoutEntry>& entries);
GPU_CALL EXPECTED_TYPE<pipelineLayout, gpuErr> createPipelineLayout(gpu& g, std::vector<bindGroupLayout>& bGLS);
GPU_CALL EXPECTED_TYPE<shader, gpuErr> createShader(gpu& g, shaderDesc desc);
GPU_CALL EXPECTED_TYPE<bindGroup, gpuErr> createBindGroup(gpu& g, std::vector<bindGroupEntry> entries, bindGroupLayout& layout);
GPU_CALL EXPECTED_TYPE<buffer, gpuErr> createBuffer(gpu& g, bufferDesc desc);
GPU_CALL EXPECTED_TYPE<gpu, gpuErr> createGPU();

GPU_CALL EXPECTED_TYPE<std::monostate, gpuErr> bufferCreateBGEAndBGLE(bufferImpl& b, bindGroupEntry& bGE, bindGroupLayoutEntry& bGLE, uint32_t offset = 0);
GPU_CALL int64_t getBufSize(buffer& b);
GPU_CALL int64_t getMaxStorageBufSize(gpu& g);
GPU_CALL EXPECTED_TYPE<std::monostate, gpuErr> setShader(gpu& g, shader& s);
GPU_CALL EXPECTED_TYPE<std::monostate, gpuErr> addBuffer(gpu& g, buffer& b);
void bufferSetData(buffer& b, fatPtr data);
void bufferSetReadBack(buffer& b, fatPtr rB);
void gpuClearBuffers(gpu& g);
GPU_CALL EXPECTED_TYPE<std::monostate, gpuErr> execGPU(gpu& g, bool shader = true);
