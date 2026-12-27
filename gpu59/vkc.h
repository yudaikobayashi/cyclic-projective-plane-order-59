// vkc.h -- minimal Vulkan compute helper (one device, one queue, storage buffers + push constants)
#pragma once
#include <vulkan/vulkan.h>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <mutex>
#define VKC(x) do{ VkResult r_=(x); if(r_!=VK_SUCCESS){ fprintf(stderr,"VK error %d at %s:%d\n",(int)r_,__FILE__,__LINE__); exit(5);} }while(0)
struct VkBuf{ VkBuffer b=VK_NULL_HANDLE; VkDeviceMemory m=VK_NULL_HANDLE; size_t size=0; void* map=nullptr; };
struct VkPipe{ VkPipeline p; VkPipelineLayout l; VkDescriptorSetLayout dsl; int nbuf; int push; };
struct Vkc{
  VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; uint32_t qf=0; VkCommandPool pool; VkCommandBuffer cb; VkFence fence; VkDescriptorPool dpool; VkQueryPool qp;
  VkPhysicalDeviceMemoryProperties mp; float tsPeriod=1; std::mutex* qmu=nullptr;
  void init(){
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion=VK_API_VERSION_1_3; ai.pApplicationName="z19";
    VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ic.pApplicationInfo=&ai; VKC(vkCreateInstance(&ic,nullptr,&inst));
    uint32_t n=0; vkEnumeratePhysicalDevices(inst,&n,nullptr); std::vector<VkPhysicalDevice> v(n); vkEnumeratePhysicalDevices(inst,&n,v.data());
    pd=VK_NULL_HANDLE; for(auto d:v){ VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(d,&p); if(p.deviceType==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU){ pd=d; tsPeriod=p.limits.timestampPeriod; fprintf(stderr,"GPU: %s\n",p.deviceName); break; } }
    if(!pd){ fprintf(stderr,"no discrete GPU\n"); exit(5); }
    vkGetPhysicalDeviceMemoryProperties(pd,&mp);
    vkGetPhysicalDeviceQueueFamilyProperties(pd,&n,nullptr); std::vector<VkQueueFamilyProperties> qfp(n); vkGetPhysicalDeviceQueueFamilyProperties(pd,&n,qfp.data());
    // prefer a compute-only queue family (async compute), else any compute
    int best=-1; for(uint32_t i=0;i<n;i++) if((qfp[i].queueFlags&VK_QUEUE_COMPUTE_BIT)&&!(qfp[i].queueFlags&VK_QUEUE_GRAPHICS_BIT)){ best=i; break; }
    if(best<0) for(uint32_t i=0;i<n;i++) if(qfp[i].queueFlags&VK_QUEUE_COMPUTE_BIT){ best=i; break; }
    qf=best; float pr=0.0f; // lowest queue priority
    VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; qi.queueFamilyIndex=qf; qi.queueCount=1; qi.pQueuePriorities=&pr;
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES}; f12.shaderInt8=VK_TRUE; f12.storageBuffer8BitAccess=VK_TRUE;
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}; f13.shaderIntegerDotProduct=VK_TRUE; f13.pNext=&f12;
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2}; f2.features.shaderInt64=VK_TRUE; f2.pNext=&f13;
    VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dc.queueCreateInfoCount=1; dc.pQueueCreateInfos=&qi; dc.pNext=&f2;
    VKC(vkCreateDevice(pd,&dc,nullptr,&dev)); vkGetDeviceQueue(dev,qf,0,&q); qmu=new std::mutex(); perThread(); }
  void initFrom(const Vkc& b){ inst=b.inst; pd=b.pd; dev=b.dev; q=b.q; qf=b.qf; mp=b.mp; tsPeriod=b.tsPeriod; qmu=b.qmu; perThread(); }
  void perThread(){
    VkCommandPoolCreateInfo pc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; pc.queueFamilyIndex=qf; pc.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; VKC(vkCreateCommandPool(dev,&pc,nullptr,&pool));
    VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ca.commandPool=pool; ca.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY; ca.commandBufferCount=1; VKC(vkAllocateCommandBuffers(dev,&ca,&cb));
    VkFenceCreateInfo fc{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VKC(vkCreateFence(dev,&fc,nullptr,&fence));
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,256}; VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets=64; dp.poolSizeCount=1; dp.pPoolSizes=&ps; dp.flags=VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT; VKC(vkCreateDescriptorPool(dev,&dp,nullptr,&dpool));
    VkQueryPoolCreateInfo qpc{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; qpc.queryType=VK_QUERY_TYPE_TIMESTAMP; qpc.queryCount=2; VKC(vkCreateQueryPool(dev,&qpc,nullptr,&qp));
  }
  uint32_t memType(uint32_t bits,VkMemoryPropertyFlags want){ for(uint32_t i=0;i<mp.memoryTypeCount;i++) if((bits>>i&1)&&(mp.memoryTypes[i].propertyFlags&want)==want) return i; fprintf(stderr,"no mem type\n"); exit(5); }
  // host-visible buffers (mapped); kind 0 = device-local (staging needed), 1 = host visible coherent (cached for readback)
  VkBuf buf(size_t size,bool host){ VkBuf B; B.size=size; if(size==0) size=16;
    VkBufferCreateInfo bc{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bc.size=size; bc.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT; VKC(vkCreateBuffer(dev,&bc,nullptr,&B.b));
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev,B.b,&mr);
    VkMemoryAllocateInfo ma{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ma.allocationSize=mr.size;
    ma.memoryTypeIndex= host? memType(mr.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT|VK_MEMORY_PROPERTY_HOST_CACHED_BIT) : memType(mr.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VKC(vkAllocateMemory(dev,&ma,nullptr,&B.m)); VKC(vkBindBufferMemory(dev,B.b,B.m,0)); if(host) VKC(vkMapMemory(dev,B.m,0,VK_WHOLE_SIZE,0,&B.map)); return B; }
  void freeBuf(VkBuf& B){ if(B.map) vkUnmapMemory(dev,B.m); vkDestroyBuffer(dev,B.b,nullptr); vkFreeMemory(dev,B.m,nullptr); B=VkBuf(); }
  void copy(VkBuf& src,VkBuf& dst,size_t n){ begin(); VkBufferCopy r{0,0,n}; vkCmdCopyBuffer(cb,src.b,dst.b,1,&r); submit(); }
  VkPipe pipe(const char* spvPath,int nbuf,int push){
    FILE* f=fopen(spvPath,"rb"); if(!f){ fprintf(stderr,"no %s\n",spvPath); exit(5);} std::vector<char> code; fseek(f,0,SEEK_END); code.resize(ftell(f)); fseek(f,0,SEEK_SET); fread(code.data(),1,code.size(),f); fclose(f);
    VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; sm.codeSize=code.size(); sm.pCode=(const uint32_t*)code.data(); VkShaderModule mod; VKC(vkCreateShaderModule(dev,&sm,nullptr,&mod));
    std::vector<VkDescriptorSetLayoutBinding> bs(nbuf); for(int i=0;i<nbuf;i++){ bs[i]={(uint32_t)i,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}; }
    VkPipe PP; PP.nbuf=nbuf; PP.push=push;
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount=nbuf; dl.pBindings=bs.data(); VKC(vkCreateDescriptorSetLayout(dev,&dl,nullptr,&PP.dsl));
    VkPushConstantRange pr{VK_SHADER_STAGE_COMPUTE_BIT,0,(uint32_t)push};
    VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pl.setLayoutCount=1; pl.pSetLayouts=&PP.dsl; pl.pushConstantRangeCount=push?1:0; pl.pPushConstantRanges=&pr; VKC(vkCreatePipelineLayout(dev,&pl,nullptr,&PP.l));
    VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cp.stage={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_COMPUTE_BIT,mod,"main",nullptr}; cp.layout=PP.l;
    VKC(vkCreateComputePipelines(dev,VK_NULL_HANDLE,1,&cp,nullptr,&PP.p)); vkDestroyShaderModule(dev,mod,nullptr); return PP; }
  void begin(){ vkResetCommandBuffer(cb,0); VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; bi.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(cb,&bi); }
  void submit(){ vkEndCommandBuffer(cb); VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount=1; si.pCommandBuffers=&cb; { std::lock_guard<std::mutex> lk(*qmu); VKC(vkQueueSubmit(q,1,&si,fence)); } VKC(vkWaitForFences(dev,1,&fence,VK_TRUE,UINT64_MAX)); vkResetFences(dev,1,&fence); }
  // dispatch; returns GPU time in ms
  double run(VkPipe& PP,std::vector<VkBuf*> bufs,const void* push,uint32_t gx,uint32_t gy=1,uint32_t gz=1){
    VkDescriptorSetAllocateInfo da{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; da.descriptorPool=dpool; da.descriptorSetCount=1; da.pSetLayouts=&PP.dsl; VkDescriptorSet ds; VKC(vkAllocateDescriptorSets(dev,&da,&ds));
    std::vector<VkDescriptorBufferInfo> bi(bufs.size()); std::vector<VkWriteDescriptorSet> w(bufs.size());
    for(size_t i=0;i<bufs.size();i++){ bi[i]={bufs[i]->b,0,VK_WHOLE_SIZE}; w[i]={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,nullptr,ds,(uint32_t)i,0,1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,nullptr,&bi[i],nullptr}; }
    vkUpdateDescriptorSets(dev,w.size(),w.data(),0,nullptr);
    begin(); vkCmdResetQueryPool(cb,qp,0,2); vkCmdWriteTimestamp(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,qp,0);
    vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_COMPUTE,PP.p); vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_COMPUTE,PP.l,0,1,&ds,0,nullptr);
    if(PP.push) vkCmdPushConstants(cb,PP.l,VK_SHADER_STAGE_COMPUTE_BIT,0,PP.push,push);
    vkCmdDispatch(cb,gx,gy,gz); vkCmdWriteTimestamp(cb,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,qp,1); submit();
    uint64_t ts[2]; vkGetQueryPoolResults(dev,qp,0,2,sizeof ts,ts,8,VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WAIT_BIT);
    vkFreeDescriptorSets(dev,dpool,1,&ds); return (ts[1]-ts[0])*tsPeriod*1e-6; }
};
