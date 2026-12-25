/* A stand-in for libvulkan.so.1 for a machine without a GPU. Mesa's software driver cannot export a
 * semaphore as a file descriptor, which Wine needs for keyed mutexes. This adds it, in one process only:
 * the descriptor names a semaphore, and an import makes the new semaphore an alias of it.
 * VK_SHIM_FAIL=N lets the Nth submission fail without doing anything (an injected failure).
 * Only for trying submit.c, it says nothing about a real driver.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#define VK_NO_PROTOTYPES
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

#define MAX 256
static PFN_vkGetInstanceProcAddr real_instance_proc;
static PFN_vkGetDeviceProcAddr real_device_proc;
static struct { VkSemaphore alias, target; } aliases[MAX];
static int alias_count, submissions;
static VkDevice the_device;
static const char extension[] = "VK_KHR_external_semaphore_fd";

__attribute__((constructor)) static void init(void)
{
    const char *path = getenv("VK_SHIM_REAL");
    void *real = dlopen(path ? path : "/usr/lib/x86_64-linux-gnu/libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!real) abort();
    real_instance_proc = (PFN_vkGetInstanceProcAddr)dlsym(real, "vkGetInstanceProcAddr");
    real_device_proc = (PFN_vkGetDeviceProcAddr)dlsym(real, "vkGetDeviceProcAddr");
}

#define REAL(name) ((PFN_##name)real_device_proc(the_device, #name))

static VkSemaphore target(VkSemaphore semaphore)
{
    int i;
    for (i = 0; i < alias_count; ++i) if (aliases[i].alias == semaphore) return aliases[i].target;
    return semaphore;
}

static VkInstance the_instance;

static VkResult shim_vkCreateInstance(const VkInstanceCreateInfo *info, const VkAllocationCallbacks *alloc, VkInstance *instance)
{
    VkResult vr = ((PFN_vkCreateInstance)real_instance_proc(NULL, "vkCreateInstance"))(info, alloc, instance);
    if (!vr) the_instance = *instance;
    return vr;
}

static VkResult shim_vkEnumerateDeviceExtensionProperties(VkPhysicalDevice device, const char *layer, uint32_t *count,
                                                          VkExtensionProperties *properties)
{
    PFN_vkEnumerateDeviceExtensionProperties real = (PFN_vkEnumerateDeviceExtensionProperties)
        real_instance_proc(the_instance, "vkEnumerateDeviceExtensionProperties");
    uint32_t space = *count;
    VkResult vr;
    if (properties)
    {
        if (!space) return VK_INCOMPLETE;
        --*count;
    }
    if ((vr = real(device, layer, count, properties))) return vr;
    if (properties)
    {
        memset(&properties[*count], 0, sizeof(*properties));
        strcpy(properties[*count].extensionName, extension);
        properties[*count].specVersion = 1;
    }
    ++*count;
    return VK_SUCCESS;
}

static VkResult shim_vkCreateDevice(VkPhysicalDevice physical, const VkDeviceCreateInfo *info,
                                    const VkAllocationCallbacks *alloc, VkDevice *device)
{
    const char *names[MAX];
    VkDeviceCreateInfo copy = *info;
    uint32_t i;
    VkResult vr;
    copy.enabledExtensionCount = 0;
    for (i = 0; i < info->enabledExtensionCount && i < MAX; ++i)
        if (strcmp(info->ppEnabledExtensionNames[i], extension))
            names[copy.enabledExtensionCount++] = info->ppEnabledExtensionNames[i];
    copy.ppEnabledExtensionNames = names;
    vr = ((PFN_vkCreateDevice)real_instance_proc(the_instance, "vkCreateDevice"))(physical, &copy, alloc, device);
    if (!vr) the_device = *device;
    return vr;
}

static VkResult shim_vkCreateSemaphore(VkDevice device, const VkSemaphoreCreateInfo *info,
                                       const VkAllocationCallbacks *alloc, VkSemaphore *semaphore)
{
    /* keep only the type */
    const VkBaseInStructure *next = info->pNext;
    VkSemaphoreCreateInfo copy = *info;
    VkSemaphoreTypeCreateInfo type;
    for (copy.pNext = NULL; next; next = next->pNext)
        if (next->sType == VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO)
        {
            type = *(const VkSemaphoreTypeCreateInfo *)next;
            type.pNext = NULL;
            copy.pNext = &type;
        }
    return REAL(vkCreateSemaphore)(device, &copy, alloc, semaphore);
}

static VkResult shim_vkGetSemaphoreFdKHR(VkDevice device, const VkSemaphoreGetFdInfoKHR *info, int *fd)
{
    VkSemaphore semaphore = target(info->semaphore);
    (void)device;
    if ((*fd = memfd_create("semaphore", MFD_CLOEXEC)) < 0 ||
        write(*fd, &semaphore, sizeof(semaphore)) != sizeof(semaphore)) return VK_ERROR_TOO_MANY_OBJECTS;
    return VK_SUCCESS;
}

static VkResult shim_vkImportSemaphoreFdKHR(VkDevice device, const VkImportSemaphoreFdInfoKHR *info)
{
    VkSemaphore semaphore;
    (void)device;
    if (alias_count == MAX || pread(info->fd, &semaphore, sizeof(semaphore), 0) != sizeof(semaphore))
        return VK_ERROR_INVALID_EXTERNAL_HANDLE;
    close(info->fd);
    aliases[alias_count].alias = info->semaphore;
    aliases[alias_count++].target = semaphore;
    return VK_SUCCESS;
}

/* malloc-fail.c, if it is loaded */
static void arm(int on)
{
    void (*func)(int) = (void (*)(int))dlsym(RTLD_DEFAULT, "malloc_fail_arm");
    if (func) func(on);
}

static VkResult shim_vkGetFenceStatus(VkDevice device, VkFence fence)
{
    VkResult vr = REAL(vkGetFenceStatus)(device, fence);
    arm(1);
    return vr;
}

static int fail(void)
{
    const char *number = getenv("VK_SHIM_FAIL");
    arm(0);
    return ++submissions == (number ? atoi(number) : 0);
}

static void trace(uint32_t batch, const char *what, VkSemaphore semaphore, uint64_t value)
{
    if (getenv("VK_SHIM_TRACE")) fprintf(stderr, "shim: submission %d batch %u %s %#lx value %#lx\n", submissions, batch, what,
                                         (unsigned long)semaphore, (unsigned long)value);
}

static VkResult shim_vkQueueSubmit(VkQueue queue, uint32_t count, const VkSubmitInfo *submits, VkFence fence)
{
    uint32_t i, j;
    if (fail()) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    for (i = 0; i < count; ++i)
    {
        const VkBaseInStructure *next;
        const VkTimelineSemaphoreSubmitInfo *values = NULL;
        VkSemaphore *waits = (VkSemaphore *)submits[i].pWaitSemaphores, *signals = (VkSemaphore *)submits[i].pSignalSemaphores;
        for (next = submits[i].pNext; next; next = next->pNext)
            if (next->sType == VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO) values = (const void *)next;
        for (j = 0; j < submits[i].waitSemaphoreCount; ++j)
        {
            waits[j] = target(waits[j]);
            trace(i, "wait", waits[j], values && j < values->waitSemaphoreValueCount ? values->pWaitSemaphoreValues[j] : ~0ull);
        }
        for (j = 0; j < submits[i].signalSemaphoreCount; ++j)
        {
            signals[j] = target(signals[j]);
            trace(i, "signal", signals[j], values && j < values->signalSemaphoreValueCount ? values->pSignalSemaphoreValues[j] : ~0ull);
        }
    }
    return REAL(vkQueueSubmit)(queue, count, submits, fence);
}

static VkResult shim_vkQueueSubmit2(VkQueue queue, uint32_t count, const VkSubmitInfo2 *submits, VkFence fence)
{
    uint32_t i, j;
    if (fail()) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    for (i = 0; i < count; ++i)
    {
        VkSemaphoreSubmitInfo *waits = (VkSemaphoreSubmitInfo *)submits[i].pWaitSemaphoreInfos;
        VkSemaphoreSubmitInfo *signals = (VkSemaphoreSubmitInfo *)submits[i].pSignalSemaphoreInfos;
        for (j = 0; j < submits[i].waitSemaphoreInfoCount; ++j)
        {
            waits[j].semaphore = target(waits[j].semaphore);
            trace(i, "wait", waits[j].semaphore, waits[j].value);
        }
        for (j = 0; j < submits[i].signalSemaphoreInfoCount; ++j)
        {
            signals[j].semaphore = target(signals[j].semaphore);
            trace(i, "signal", signals[j].semaphore, signals[j].value);
        }
    }
    return REAL(vkQueueSubmit2)(queue, count, submits, fence);
}

static PFN_vkVoidFunction find(const char *name)
{
#define X(func) if (!strcmp(name, #func)) return (PFN_vkVoidFunction)shim_##func;
    X(vkCreateSemaphore) X(vkGetSemaphoreFdKHR) X(vkImportSemaphoreFdKHR) X(vkQueueSubmit) X(vkQueueSubmit2) X(vkGetFenceStatus)
#undef X
    if (!strcmp(name, "vkQueueSubmit2KHR")) return (PFN_vkVoidFunction)shim_vkQueueSubmit2;
    return NULL;
}

__attribute__((visibility("default"))) PFN_vkVoidFunction vkGetDeviceProcAddr(VkDevice device, const char *name)
{
    PFN_vkVoidFunction func = find(name);
    return func ? func : real_device_proc(device, name);
}

__attribute__((visibility("default"))) PFN_vkVoidFunction vkGetInstanceProcAddr(VkInstance instance, const char *name)
{
    PFN_vkVoidFunction func;
    if (!strcmp(name, "vkCreateInstance")) return (PFN_vkVoidFunction)shim_vkCreateInstance;
    if (!strcmp(name, "vkEnumerateDeviceExtensionProperties")) return (PFN_vkVoidFunction)shim_vkEnumerateDeviceExtensionProperties;
    if (!strcmp(name, "vkCreateDevice")) return (PFN_vkVoidFunction)shim_vkCreateDevice;
    if (!strcmp(name, "vkGetDeviceProcAddr")) return (PFN_vkVoidFunction)vkGetDeviceProcAddr;
    if (!strcmp(name, "vkGetInstanceProcAddr")) return (PFN_vkVoidFunction)vkGetInstanceProcAddr;
    func = find(name);
    return func ? func : real_instance_proc(instance, name);
}
