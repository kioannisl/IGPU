#include "../include/IGPU.hpp"
#include <cassert>
#include <vector>
#include <atomic>
#include <iostream>
#include <chrono>
#include <thread>
#include <expected>
#include <string>
#include <cstring>
//using namespace iG; <- wegen so etwas bekomme ich linker error :|

#define DIE std::exit(EXIT_FAILURE);

std::string wgpuStrToStlStr(WGPUStringView str)
{
	if (str.data == nullptr)
		return "";

	if (str.length == WGPU_STRLEN)
		return std::string(str.data);

	return std::string(str.data, str.length);
};

WGPUStringView stlStrToWGPUStr(std::string& str) {
	return {
		.data = str.data(),
		.length = str.size(),
	};
}

template<typename t, typename e>
gpuExpected<t, e> createExpected(t v) {
	return {
		v,
	};
}

template<typename t, typename e>
gpuExpected<t, e> createUnexpected(e v) {
	return {
		v,
	};
}

const WGPUShaderStage defaultBGLEVisibility = WGPUShaderStage_Compute;
const uint32_t defaultBindingArraySize = 0;
const bool defaultHasDynamicOffset = false;
const bool defaultMappedAtCreation = false;

#define CREATE_RETURN(v, t, f) (std::shared_ptr<t>{&v, f})

void bindGroupLayoutRelease(WGPUBindGroupLayout* v) {
	if (v) { wgpuBindGroupLayoutRelease(*v); }
}

void pipelineLayoutRelease(WGPUPipelineLayout* v) {
	if (v) { wgpuPipelineLayoutRelease(*v); }
}

void computePipelineRelease(WGPUComputePipeline* v) {
	if (v) { wgpuComputePipelineRelease(*v); }
}

GPU_CALL int64_t getBufSize(buffer& b) {
	return wgpuBufferGetSize(b->buf);
}

void gpuImplRelease(gpuImpl* v) {
	if (v->queue) { wgpuQueueRelease(v->queue); };
	if (v->device) { wgpuDeviceRelease(v->device); };
	if (v->adapter) { wgpuAdapterRelease(v->adapter); };
	if (v->instance) { wgpuInstanceRelease(v->instance); };
	PRINT_INFO << "Destroyed gpu instance.\n";
};

void bindGroupRelease(WGPUBindGroup* v) {
	if (v) { wgpuBindGroupRelease(*v); }
}

void bufferImplRelease(bufferImpl* v) {
	if (v->buf) { wgpuBufferDestroy(v->buf); }
}

void shaderImplRelease(shaderImpl* v) {
	if (v->s) { wgpuShaderModuleRelease(v->s); }
};

GPU_CALL EXPECTED_TYPE<bindGroupLayout, gpuErr> createBindGroupLayout(gpu& g, std::vector<bindGroupLayoutEntry>& entries) {
	WGPUDevice dev = g->device;
	std::vector<WGPUBindGroupLayoutEntry> es{};
	std::vector<uint32_t> ids{};
	es.resize(entries.size());
	ids.reserve(entries.size());
	for (size_t i = 0; i < es.size(); i++) {
		uint32_t id = entries[i].idx;
		if (std::find(ids.begin(), ids.end(), id) != ids.end()) {
			return createUnexpected<bindGroupLayout, gpuErr>(gpuErr::multipleSameIdx);
		}
		ids.push_back(id);
		WGPUBindGroupLayoutEntry bGLE = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
		bGLE.binding = id;
		bGLE.visibility = defaultBGLEVisibility;
		bGLE.bindingArraySize = defaultBindingArraySize;
		bGLE.buffer.type = entries[i].type;
		bGLE.buffer.hasDynamicOffset = defaultHasDynamicOffset;
		bGLE.buffer.minBindingSize = entries[i].size;
		es[i] = bGLE;
	}

	WGPUBindGroupLayoutDescriptor desc = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
	desc.entries = es.data();
	desc.entryCount = es.size();
	WGPUBindGroupLayout* temp = new WGPUBindGroupLayout{ wgpuDeviceCreateBindGroupLayout(dev, &desc) };

	return createExpected<bindGroupLayout, gpuErr>(CREATE_RETURN(*temp, WGPUBindGroupLayout, bindGroupLayoutRelease));
};

GPU_CALL EXPECTED_TYPE<pipelineLayout, gpuErr> createPipelineLayout(gpu& g, std::vector<bindGroupLayout>& bGLS) {
	WGPUPipelineLayoutDescriptor desc = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
	std::vector<WGPUBindGroupLayout> vBGLS{};
	vBGLS.resize(bGLS.size());
	for (size_t i = 0; i < vBGLS.size(); i++) {
		vBGLS[i] = *bGLS[i];
	}
	desc.bindGroupLayoutCount = bGLS.size();
	desc.bindGroupLayouts = vBGLS.data();
	WGPUPipelineLayout* pLayout = new WGPUPipelineLayout{ wgpuDeviceCreatePipelineLayout(g->device, &desc) };
	return createExpected<pipelineLayout, gpuErr>(CREATE_RETURN(*pLayout, WGPUPipelineLayout, pipelineLayoutRelease));
}

GPU_CALL EXPECTED_TYPE<computePipeline, gpuErr> createComputePipeline(gpu& g, pipelineLayout& pipeLayout) {
	WGPUDevice dev = g->device;
	shaderImpl s = *g->shader;
	WGPUComputePipelineDescriptor desc = WGPU_COMPUTE_PIPELINE_DESCRIPTOR_INIT;
	desc.compute.entryPoint = stlStrToWGPUStr(s.eP);
	desc.compute.module = s.s;
	desc.layout = *pipeLayout;
	WGPUComputePipeline* compLayout = new WGPUComputePipeline{ wgpuDeviceCreateComputePipeline(dev, &desc) };
	return createExpected<computePipeline, gpuErr>(CREATE_RETURN(*compLayout, WGPUComputePipeline, computePipelineRelease));
}

GPU_CALL EXPECTED_TYPE<bindGroup, gpuErr> createBindGroup(gpu& g, std::vector<bindGroupEntry> entries, bindGroupLayout& layout) {
	if (entries.size() > g->limits.maxBindingsPerBindGroup) {
		return createUnexpected<bindGroup, gpuErr>(gpuErr::limitExceeded);
	}
	WGPUDevice dev = g->device;
	std::vector<WGPUBindGroupEntry> es{};
	std::vector<uint32_t> ids{};
	es.resize(entries.size());
	ids.reserve(entries.size());
	for (size_t i = 0; i < es.size(); i++) {
		uint32_t id = entries[i].idx;
		if (std::find(ids.begin(), ids.end(), id) != ids.end()) {
			return createUnexpected<bindGroup, gpuErr>(gpuErr::multipleSameIdx);
		}
		ids.push_back(id);
		WGPUBindGroupEntry bGE = WGPU_BIND_GROUP_ENTRY_INIT;
		bGE.binding = id;
		bGE.buffer = entries[i].buf;
		bGE.offset = entries[i].offset;
		bGE.size = wgpuBufferGetSize(bGE.buffer);
		es[i] = bGE;
	}
	WGPUBindGroupDescriptor desc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
	desc.entries = es.data();
	desc.entryCount = es.size();
	desc.layout = *layout;
	WGPUBindGroup* temp = new WGPUBindGroup{ wgpuDeviceCreateBindGroup(dev, &desc) };
	return createExpected<bindGroup, gpuErr>(CREATE_RETURN(*temp, WGPUBindGroup, bindGroupRelease));
}

GPU_CALL EXPECTED_TYPE<buffer, gpuErr> createBuffer(gpu& g, bufferDesc desc) {
	if (desc.type == bufferType::uniform) {
		if (desc.readBack.size != 0) {
			return createUnexpected<buffer, gpuErr>(gpuErr::readbackWithUniformNotPossible);
		}
	}
	if (desc.size > g->limits.maxBufferSize) {
		return createUnexpected<buffer, gpuErr>(gpuErr::limitExceeded);
	}
	WGPUDevice dev = g->device;
	WGPUBufferDescriptor bufDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
	bufDesc.mappedAtCreation = defaultMappedAtCreation;
	bufDesc.size = desc.size;
	bufDesc.usage = WGPUBufferUsage_CopySrc | WGPUBufferUsage_CopyDst;
	if (desc.type == bufferType::uniform) {
		bufDesc.usage = bufDesc.usage | WGPUBufferUsage_Uniform;
		if (desc.size > g->limits.maxUniformBufferBindingSize) {
			return createUnexpected<buffer, gpuErr>(gpuErr::limitExceeded);
		}
	}
	else if (desc.type == bufferType::storage) {
		bufDesc.usage = bufDesc.usage | WGPUBufferUsage_Storage;
		if (desc.size > g->limits.maxStorageBufferBindingSize) {
			return createUnexpected<buffer, gpuErr>(gpuErr::limitExceeded);
		}
	}
	else {
		return createUnexpected<buffer, gpuErr>(gpuErr::invldEnum);
	}
	bufferImpl* temp = new bufferImpl;
	temp->buf = wgpuDeviceCreateBuffer(dev, &bufDesc);
	temp->data = desc.data;
	temp->idx = desc.idx;
	temp->readBack = desc.readBack;
	auto idk = bufferCreateBGEAndBGLE(*temp, temp->bGE, temp->bGLE);;
	if (idk.isError()) {
		gpuErr err;
		idk.getError(err);
		PRINT_ERROR << "bufferCreateBGEAndBGLE returned an unexpected value: " << sc<enumInt>(err) << "\n";
		DIE;
	}
	return createExpected<buffer, gpuErr>(CREATE_RETURN(*temp, bufferImpl, bufferImplRelease));
}

GPU_CALL EXPECTED_TYPE<std::monostate, gpuErr> bufferCreateBGEAndBGLE(bufferImpl& b, bindGroupEntry& bGE, bindGroupLayoutEntry& bGLE, uint32_t offset/* = 0*/) {
	WGPUBufferBindingType type{};
	WGPUBufferUsage usage = wgpuBufferGetUsage(b.buf);
	if (usage & WGPUBufferUsage_Storage) {
		type = WGPUBufferBindingType_Storage;
	}
	else if (usage & WGPUBufferUsage_Uniform) {
		type = WGPUBufferBindingType_Uniform;
	}
	else {
		return createUnexpected<std::monostate, gpuErr>(gpuErr::invldEnum);
	}
	bindGroupLayoutEntry resBGLE{};
	resBGLE.idx = b.idx;
	resBGLE.size = wgpuBufferGetSize(b.buf);
	resBGLE.type = type;
	bGLE = resBGLE;
	bindGroupEntry resBGE{};
	resBGE.buf = b.buf;
	resBGE.idx = b.idx;
	resBGE.offset = offset;
	bGE = resBGE;
	return createExpected<std::monostate, gpuErr>({});
}

GPU_CALL EXPECTED_TYPE<shader, gpuErr> createShader(gpu& g, shaderDesc desc) {
	WGPUDevice dev = g->device;
	WGPUShaderSourceWGSL wgslSource = WGPU_SHADER_SOURCE_WGSL_INIT;
	wgslSource.chain.sType = WGPUSType_ShaderSourceWGSL;
	wgslSource.code.data = desc.src.data();
	wgslSource.code.length = desc.src.length();

	WGPUShaderModuleDescriptor shaderDesc = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
	shaderDesc.nextInChain = &wgslSource.chain;
	if (desc.x > g->limits.maxComputeWorkgroupsPerDimension) {
		return createUnexpected<shader, gpuErr>(gpuErr::limitExceeded);
	}
	if (desc.y > g->limits.maxComputeWorkgroupsPerDimension) {
		return createUnexpected<shader, gpuErr>(gpuErr::limitExceeded);
	}
	if (desc.z > g->limits.maxComputeWorkgroupsPerDimension) {
		return createUnexpected<shader, gpuErr>(gpuErr::limitExceeded);
	}
 	WGPUShaderModule shaderModule = wgpuDeviceCreateShaderModule(dev, &shaderDesc);
	shaderImpl* res = new shaderImpl;
	res->s = shaderModule;
	res->eP = desc.entryPoint;
	res->x = desc.x;
	res->y = desc.y;
	res->z = desc.z;
	return createExpected<shader, gpuErr>(CREATE_RETURN(*res, shaderImpl, shaderImplRelease));
}

GPU_CALL EXPECTED_TYPE<gpu, gpuErr> createGPU() {
	WGPUInstanceDescriptor instanceDesc = {};
	WGPUInstance instance = wgpuCreateInstance(&instanceDesc);

	WGPURequestAdapterOptions adapterOptions = WGPU_REQUEST_ADAPTER_OPTIONS_INIT;
	adapterOptions.powerPreference = WGPUPowerPreference_HighPerformance;
	WGPURequestAdapterCallbackInfo adapterCallback{};
	WGPUAdapter adapter{};
	std::atomic<bool> fin{ false };
	adapterCallback.mode = WGPUCallbackMode_AllowSpontaneous;
	adapterCallback.userdata1 = &adapter;
	adapterCallback.userdata2 = &fin;
	adapterCallback.callback =
		[]
		(WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView message, void* userdata1, void* userdata2)
		{
			if (status != WGPURequestAdapterStatus_Success) {
				PRINT_ERROR << "Failed to get adapter. status: " << status << "\n" << "Message: " << wgpuStrToStlStr(message) << "\n";
				DIE;
			}
			WGPUAdapter& adap = *rc<WGPUAdapter*>(userdata1);
			std::atomic<bool>& fin = *rc<std::atomic<bool>*>(userdata2);
			adap = adapter;
			fin = true;
		};
	wgpuInstanceRequestAdapter(instance, &adapterOptions, adapterCallback);
	while (!fin) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		wgpuInstanceProcessEvents(instance);
	}

	WGPUDeviceDescriptor devDesc = WGPU_DEVICE_DESCRIPTOR_INIT;
	devDesc.uncapturedErrorCallbackInfo = {};
	devDesc.uncapturedErrorCallbackInfo.callback =
		[]
		(WGPUDevice const* device, WGPUErrorType type, WGPUStringView message, void* userdata1, void* userdata2)
		{
			UNUSED(userdata1);
			UNUSED(userdata2);
			if (type != WGPUErrorType_NoError) {
				PRINT_ERROR << "Uncaptured gpuError: " << device << ", " << type << "\n" << "Message:\n" << wgpuStrToStlStr(message) << "\n";
				DIE;
			}
		};

	devDesc.deviceLostCallbackInfo = {};
	devDesc.deviceLostCallbackInfo.mode = WGPUCallbackMode_AllowSpontaneous;
	devDesc.deviceLostCallbackInfo.callback =
		[]
		(WGPUDevice const* device, WGPUDeviceLostReason reason, WGPUStringView message, void* userdata1, void* userdata2)
		{
			UNUSED(userdata1);
			UNUSED(userdata2);
			PRINT_INFO << "Lost device: " << device << ", " << reason << "\n" << "Message: " << wgpuStrToStlStr(message) << "\n";
			if (reason != WGPUDeviceLostReason_Destroyed) {
				PRINT_ERROR << "Exiting.";
				DIE;
			}
		};

	WGPURequestDeviceCallbackInfo deviceCallback{};
	WGPUDevice device{};
	deviceCallback.mode = WGPUCallbackMode_AllowSpontaneous;
	fin = false;
	deviceCallback.userdata1 = &device;
	deviceCallback.userdata2 = &fin;
	deviceCallback.callback =
		[]
		(WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView message, void* userdata1, void* userdata2)
		{
			if (status != WGPURequestDeviceStatus_Success) {
				PRINT_ERROR << "Failed to get device. status: " << status << "\n" << "Message: " << wgpuStrToStlStr(message) << "\n";
				DIE;
			}
			WGPUDevice& dev = *rc<WGPUDevice*>(userdata1);
			std::atomic<bool>& fin = *rc< std::atomic<bool>*>(userdata2);
			dev = device;
			fin = true;
		};

	wgpuAdapterRequestDevice(adapter, &devDesc, deviceCallback);
	while (!fin) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		wgpuInstanceProcessEvents(instance);
	}

	gpuImpl* res = new gpuImpl;
	res->instance = instance;
	res->adapter = adapter;
	res->device = device;
	res->limits = {};
	WGPUStatus getLimitsRes = wgpuDeviceGetLimits(res->device, &(res->limits));
	if (getLimitsRes != WGPUStatus_Success) {
		wgpuDeviceRelease(res->device);
		wgpuAdapterRelease(res->adapter);
		wgpuInstanceRelease(res->instance);
		delete res;
		return createUnexpected<gpu, gpuErr>((gpuErr::failedToGetLimits));
	}
	res->queue = wgpuDeviceGetQueue(res->device);
	return createExpected<gpu, gpuErr>(CREATE_RETURN(*res, gpuImpl, gpuImplRelease));
}

GPU_CALL int64_t getMaxStorageBufSize(gpu& g) {
	return std::min(g->limits.maxStorageBufferBindingSize, g->limits.maxBufferSize);
}

GPU_CALL EXPECTED_TYPE<std::monostate, gpuErr> setShader(gpu& g, shader& s) {
	g->shader = s;
	g->shader->valid = true;
	return createExpected<std::monostate, gpuErr>({});
}

GPU_CALL EXPECTED_TYPE<std::monostate, gpuErr> addBuffer(gpu& g, buffer& b) {
	g->bufs.push_back(b);
	g->cashe.valid = false;
	return createExpected<std::monostate, gpuErr>({});
}

void bufferSetData(buffer& b, fatPtr data) {
	b->data = data;
}

void bufferSetReadBack(buffer& b, fatPtr rB) {
	b->readBack = rB;
}

void gpuClearBuffers(gpu& g) {
	g->cashe.valid = false;
	g->bufs = {};
}

GPU_CALL EXPECTED_TYPE<std::monostate, gpuErr> execGPU(gpu& g, bool shader) {
	if (shader && !g->shader->valid) {
		return createUnexpected<std::monostate, gpuErr>(gpuErr::invldShader);
	}

	uint32_t uniformAmount{}, storageAmount{};
	for (size_t i = 0; i < g->bufs.size(); i++) {
		WGPUFlags bUsage = wgpuBufferGetUsage(g->bufs[i]->buf);
		if (bUsage & WGPUBufferUsage_Storage) {
			storageAmount++;
		}
		else if (bUsage & WGPUBufferUsage_Uniform) {
			uniformAmount++;
		}
		else {
			return createUnexpected<std::monostate, gpuErr>(gpuErr::invldEnum);
		}
	}
	if (storageAmount > g->limits.maxStorageBuffersPerShaderStage) {
		return createUnexpected<std::monostate, gpuErr>(gpuErr::limitExceeded);
	}
	if (uniformAmount > g->limits.maxUniformBuffersPerShaderStage) {
		return createUnexpected<std::monostate, gpuErr>(gpuErr::limitExceeded);
	}

	std::vector<bindGroupLayoutEntry> bGLES{};
	std::vector<bindGroupEntry> bGES{};
	bGES.resize(g->bufs.size());
	bGLES.resize(g->bufs.size());
	for (size_t i = 0; i < g->bufs.size(); i++) {
		bGES[i] = g->bufs[i]->bGE;
		bGLES[i] = g->bufs[i]->bGLE;
	}

	if (!g->cashe.valid) {
		auto bGLExp = createBindGroupLayout(g, bGLES);
		if (bGLExp.isError()) {
			gpuErr err;
			bGLExp.getError(err);
			PRINT_ERROR << "createBindGroupLayout returned an unexpected value: " << sc<enumInt>(err) << "\n";
			DIE;
		}
		bGLExp.getValue(g->cashe.bGL);
		std::vector<bindGroupLayout> bGLS{ g->cashe.bGL };
		auto pipeLayExp = createPipelineLayout(g, bGLS);
		if (pipeLayExp.isError()) {
			gpuErr err;
			pipeLayExp.getError(err);
			PRINT_ERROR << "createPipelineLayout returned an unexpected value: " << sc<enumInt>(err) << "\n";
			DIE;
		}
		pipeLayExp.getValue(g->cashe.pL);
		auto compPipeExp = createComputePipeline(g, g->cashe.pL);
		if (compPipeExp.isError()) {
			gpuErr err;
			compPipeExp.getError(err);
			PRINT_ERROR << "createPipelineLayout returned an unexpected value: " << sc<enumInt>(err) << "\n";
			DIE;
		}
		compPipeExp.getValue(g->cashe.cP);
		auto bGExp = createBindGroup(g, bGES, g->cashe.bGL);
		if (bGExp.isError()) {
			gpuErr err;
			bGExp.getError(err);
			PRINT_ERROR << "createBindGroup returned an unexpected value: " << sc<enumInt>(err) << "\n";
			DIE;
		}
		bGExp.getValue(g->cashe.bG);
		g->cashe.valid = true;
	}

	WGPUCommandEncoderDescriptor comEncDesc = WGPU_COMMAND_ENCODER_DESCRIPTOR_INIT;
	WGPUCommandEncoder comEnc = wgpuDeviceCreateCommandEncoder(g->device, &comEncDesc);
	WGPUComputePassDescriptor comEncPassDesc = WGPU_COMPUTE_PASS_DESCRIPTOR_INIT;
	if (shader) {
		WGPUComputePassEncoder pass = wgpuCommandEncoderBeginComputePass(comEnc, &comEncPassDesc);
		wgpuComputePassEncoderSetPipeline(pass, *g->cashe.cP);
		wgpuComputePassEncoderSetBindGroup(pass, 0, *g->cashe.bG, 0, nullptr);
		wgpuComputePassEncoderDispatchWorkgroups(pass, g->shader->x, g->shader->y, g->shader->z);
		wgpuComputePassEncoderEnd(pass);
	}

	WGPUBufferDescriptor stagingBufferDesc = WGPU_BUFFER_DESCRIPTOR_INIT;
	stagingBufferDesc.usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst;
	stagingBufferDesc.mappedAtCreation = false;
	for (size_t i = 0; i < g->bufs.size(); i++) {
		stagingBufferDesc.size += wgpuBufferGetSize((*g->bufs[i]).buf);
	}
	WGPUBuffer stagingBuffer = wgpuDeviceCreateBuffer(g->device, &stagingBufferDesc);
	
	uint64_t lastCopyOffset = 0;
	for (size_t i = 0; i < g->bufs.size(); i++) {
		uint64_t sBufSize = wgpuBufferGetSize((*g->bufs[i]).buf);
		wgpuCommandEncoderCopyBufferToBuffer(comEnc, (*g->bufs[i]).buf, 0, stagingBuffer, lastCopyOffset, sBufSize);
		lastCopyOffset += sBufSize;
	}

	WGPUCommandBufferDescriptor cBufDesc = WGPU_COMMAND_BUFFER_DESCRIPTOR_INIT;
	WGPUCommandBuffer cBuf = wgpuCommandEncoderFinish(comEnc, &cBufDesc);
	for (size_t i = 0; i < g->bufs.size(); i++) {
		if ((*g->bufs[i]).data.data == 0) {
			continue;
		}
		uint64_t dBufSize = (*g->bufs[i]).data.size;
		uint64_t gBufSize = wgpuBufferGetSize((*g->bufs[i]).buf);
		if (gBufSize < dBufSize) {
			wgpuBufferDestroy(stagingBuffer);
			return createUnexpected<std::monostate, gpuErr>(gpuErr::bufferSizeSmallerThanDataSize);
		};
		wgpuQueueWriteBuffer(g->queue, (*g->bufs[i]).buf, 0, (*g->bufs[i]).data.data, dBufSize);
	}

	WGPUQueueWorkDoneCallbackInfo queueWorkDoneCallback{};
	std::atomic<bool> fin{ false };
	queueWorkDoneCallback.userdata1 = &fin;
	queueWorkDoneCallback.mode = WGPUCallbackMode_AllowSpontaneous;
	queueWorkDoneCallback.callback =
		[]
		(WGPUQueueWorkDoneStatus status, WGPUStringView message, void* userdata1, void* userdata2)
		{
			UNUSED(userdata1);
			UNUSED(userdata2);
			if (status != WGPUQueueWorkDoneStatus_Success) {
				PRINT_ERROR << "Queue work down gpuError: " << status << "\n" << "Message: " << wgpuStrToStlStr(message) << "\n";
				DIE;
			}
			std::atomic<bool>& fin = *rc<std::atomic<bool>*>(userdata1);
			fin = true;
		};

	wgpuQueueSubmit(g->queue, 1, &cBuf);
	wgpuQueueOnSubmittedWorkDone(g->queue, queueWorkDoneCallback);
	while (!fin) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		wgpuInstanceProcessEvents(g->instance);
	}

	WGPUBufferMapCallbackInfo mapCallback{};
	fin = false;
	mapCallback.mode = WGPUCallbackMode_AllowSpontaneous;
	mapCallback.userdata1 = &fin;
	mapCallback.callback =
		[]
		(WGPUMapAsyncStatus status, WGPUStringView message, void* userdata1, void* userdata2)
		{
			UNUSED(userdata2);
			if (status != WGPUMapAsyncStatus_Success) {
				PRINT_ERROR << "Unable to map staging buffer\n" << "Message: " << wgpuStrToStlStr(message) << "\n";
				DIE;
			}
			std::atomic<bool>& fin = *rc<std::atomic<bool>*>(userdata1);
			fin = true;
		};

	wgpuBufferMapAsync(stagingBuffer, WGPUMapMode_Read, 0, wgpuBufferGetSize(stagingBuffer), mapCallback);
	while (!fin) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		wgpuInstanceProcessEvents(g->instance);
	}
	const uint8_t* bPtr = rc<const uint8_t*>(
		wgpuBufferGetConstMappedRange(stagingBuffer, 0, stagingBufferDesc.size) //wgpuBufferGetMappedRange gibt null zurück
	);

	uint64_t lastMemCopyOffset = 0;
	for (size_t i = 0; i < g->bufs.size(); i++) {
		//static uint64_t lastOffset = 0; <- static bezieht sich indem Fall zur Funktion und nicht der For-Loop -> Bug
		uint64_t dBufSize = wgpuBufferGetSize((*g->bufs[i]).buf);
		uint64_t readBackSize = (*g->bufs[i]).readBack.size;
		if (readBackSize == 0) {
			lastMemCopyOffset += dBufSize;
			continue;
		}
		if (dBufSize > readBackSize) {
			wgpuBufferUnmap(stagingBuffer);
			wgpuBufferDestroy(stagingBuffer);
			return createUnexpected<std::monostate, gpuErr>(gpuErr::bufferSizeBiggerThanReadBackSize);
		}
		uint8_t* dPtr = (*g->bufs[i]).readBack.data;
		std::memcpy(dPtr, bPtr + lastMemCopyOffset, dBufSize);
		lastMemCopyOffset += dBufSize;
	}

	wgpuBufferUnmap(stagingBuffer);
	wgpuBufferDestroy(stagingBuffer);
	return createExpected<std::monostate, gpuErr>({});
}
