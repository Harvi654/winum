/* Does a failed queue submission release a keyed mutex with a fence value that nobody will signal?
 * Finding R04. Needs a Vulkan device with VK_KHR_win32_keyed_mutex.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define VK_USE_PLATFORM_WIN32_KHR
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

#define WAIT_MS 2000      /* how long a signal may take */
#define CASE_MS 25000     /* then the case is killed */
#define MS_TO_NS(ms) ((uint64_t)(ms) * 1000000)

/* Public D3DKMT calls of gdi32. They put a memory, a keyed mutex and a fence behind one handle, like
 * a shared texture of Direct3D 11, so that no Direct3D implementation is needed. */
typedef UINT kmt;
struct open_info { kmt allocation; const void *data; UINT size; UINT64 address; ULONG_PTR reserved[6]; };
struct open_resource { kmt device; HANDLE nt; UINT count; struct open_info *info; UINT runtime_size; void *runtime;
                       UINT driver_size; void *driver; UINT total_size; void *total; kmt resource, mutex;
                       void *mutex_data; UINT mutex_size; kmt sync; };
struct open_sync { HANDLE nt; kmt sync; };
struct open_mutex { HANDLE nt; kmt mutex; void *data; UINT size; };
struct create_mutex { UINT64 key; kmt global, local; void *data; UINT size, flags; };
struct acquire { kmt local; UINT64 key; LARGE_INTEGER *timeout; UINT64 fence; };
struct release { kmt local; UINT64 key, fence; };
struct attributes { ULONG length; HANDLE root; void *name; ULONG flags; void *sd, *qos; };

static LONG (WINAPI *p_open_resource)(struct open_resource *);
static LONG (WINAPI *p_open_sync)(struct open_sync *);
static LONG (WINAPI *p_open_mutex)(struct open_mutex *);
static LONG (WINAPI *p_create_mutex)(struct create_mutex *);
static LONG (WINAPI *p_acquire)(struct acquire *);
static LONG (WINAPI *p_release)(struct release *);
static LONG (WINAPI *p_share)(UINT, const kmt *, struct attributes *, UINT, HANDLE *);

static PFN_vkGetInstanceProcAddr p_vkGetInstanceProcAddr;
#define FUNCS X(vkAllocateMemory) X(vkCreateFence) X(vkCreateSemaphore) X(vkGetDeviceQueue) X(vkGetFenceStatus) \
    X(vkGetMemoryWin32HandleKHR) X(vkGetSemaphoreCounterValue) X(vkGetSemaphoreWin32HandleKHR) \
    X(vkQueueSubmit) X(vkQueueSubmit2) X(vkSignalSemaphore) X(vkWaitForFences) X(vkWaitSemaphores)
#define X(name) static PFN_##name p_##name;
FUNCS
#undef X

static VkDevice device;
static VkQueue queue;
static uint32_t memory_type;
static int path; /* 1 vkQueueSubmit, 2 vkQueueSubmit2 */

/* what a shared texture consists of */
struct shared
{
    VkDeviceMemory memory;  /* imported, with keyed mutex */
    VkSemaphore semaphore;  /* the fence of the mutex */
    kmt other;              /* another handle of the mutex */
    UINT64 fence;           /* fence value from the last acquire of the other handle */
};

#define CHECK(expr) do { long r_ = (long)(expr); if (r_) { printf("setup_failed line=%d ret=%ld step=%.48s\n", __LINE__, r_, #expr); return FALSE; } } while (0)

static BOOL load_kmt(void)
{
    HMODULE gdi = LoadLibraryW(L"gdi32.dll");
    union { FARPROC proc; void *ptr; } u;
#define GET(var, name) u.proc = GetProcAddress(gdi, name); memcpy(&var, &u.ptr, sizeof(var)); \
    if (!var) { printf("missing=%s\n", name); return FALSE; }
    GET(p_open_resource, "D3DKMTOpenResourceFromNtHandle")
    GET(p_open_sync, "D3DKMTOpenSyncObjectFromNtHandle")
    GET(p_open_mutex, "D3DKMTOpenKeyedMutexFromNtHandle")
    GET(p_create_mutex, "D3DKMTCreateKeyedMutex2")
    GET(p_acquire, "D3DKMTAcquireKeyedMutex")
    GET(p_release, "D3DKMTReleaseKeyedMutex")
    GET(p_share, "D3DKMTShareObjects")
#undef GET
    return TRUE;
}

static BOOL load_vulkan(void)
{
    static const char *const names[] = { "VK_KHR_external_memory_win32", "VK_KHR_external_semaphore_win32",
                                         "VK_KHR_win32_keyed_mutex" };
    VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3};
    VkInstanceCreateInfo instance_info = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
    VkPhysicalDeviceVulkan13Features features13 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
                                                   .synchronization2 = VK_TRUE};
    VkPhysicalDeviceVulkan12Features features12 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
                                                   .pNext = &features13, .timelineSemaphore = VK_TRUE};
    float priority = 1;
    VkDeviceQueueCreateInfo queue_info = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1,
                                          .pQueuePriorities = &priority};
    VkDeviceCreateInfo device_info = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &features12,
                                      .queueCreateInfoCount = 1, .pQueueCreateInfos = &queue_info,
                                      .enabledExtensionCount = 3, .ppEnabledExtensionNames = names};
    HMODULE module = LoadLibraryW(L"vulkan-1.dll");
    union { FARPROC proc; PFN_vkGetInstanceProcAddr func; } u;
    PFN_vkGetDeviceProcAddr p_vkGetDeviceProcAddr;
    VkPhysicalDeviceMemoryProperties memory;
    VkPhysicalDeviceProperties properties;
    VkPhysicalDevice physical;
    VkInstance instance;
    uint32_t count = 1;
    VkResult vr;

    if (!module) { printf("no vulkan-1.dll\n"); return FALSE; }
    u.proc = GetProcAddress(module, "vkGetInstanceProcAddr");
    p_vkGetInstanceProcAddr = u.func;
    CHECK(((PFN_vkCreateInstance)p_vkGetInstanceProcAddr(NULL, "vkCreateInstance"))(&instance_info, NULL, &instance));
#define INSTANCE(name) ((PFN_##name)p_vkGetInstanceProcAddr(instance, #name))
    vr = INSTANCE(vkEnumeratePhysicalDevices)(instance, &count, &physical);
    if ((vr && vr != VK_INCOMPLETE) || !count) { printf("no device\n"); return FALSE; }
    INSTANCE(vkGetPhysicalDeviceProperties)(physical, &properties);
    INSTANCE(vkGetPhysicalDeviceMemoryProperties)(physical, &memory);
    while (memory_type < memory.memoryTypeCount &&
           !(memory.memoryTypes[memory_type].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) ++memory_type;
    if (path == 1) printf("vendor=%#lx driver=%#lx\n", (long)properties.vendorID, (long)properties.driverVersion);
    CHECK(INSTANCE(vkCreateDevice)(physical, &device_info, NULL, &device));
    p_vkGetDeviceProcAddr = INSTANCE(vkGetDeviceProcAddr);
#undef INSTANCE
#define X(name) if (!(p_##name = (PFN_##name)p_vkGetDeviceProcAddr(device, #name))) { printf("missing=" #name "\n"); return FALSE; }
    FUNCS
#undef X
    p_vkGetDeviceQueue(device, 0, 0, &queue);
    return TRUE;
}

static BOOL create_shared(struct shared *shared)
{
    static const VkExternalMemoryHandleTypeFlagBits type = VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D11_TEXTURE_BIT;
    VkExportMemoryAllocateInfo export = {.sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO, .handleTypes = type};
    VkMemoryAllocateInfo alloc = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .pNext = &export,
                                  .allocationSize = 65536, .memoryTypeIndex = memory_type};
    VkMemoryGetWin32HandleInfoKHR get_memory = {.sType = VK_STRUCTURE_TYPE_MEMORY_GET_WIN32_HANDLE_INFO_KHR, .handleType = type};
    VkExportSemaphoreCreateInfo export_semaphore = {.sType = VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO,
                                                    .handleTypes = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT};
    VkSemaphoreTypeCreateInfo timeline = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO, .pNext = &export_semaphore,
                                          .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE};
    VkSemaphoreCreateInfo semaphore = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, .pNext = &timeline};
    VkSemaphoreGetWin32HandleInfoKHR get_semaphore = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_GET_WIN32_HANDLE_INFO_KHR,
                                                      .handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT};
    VkImportMemoryWin32HandleInfoKHR import = {.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_WIN32_HANDLE_INFO_KHR, .handleType = type};
    static char runtime[4096], driver[4096], total[65536];
    struct attributes attr = {.length = sizeof(attr)};
    struct create_mutex mutex = {.flags = 1 /* NtSecuritySharing */};
    struct open_info info = {0};
    struct open_resource resource = {.count = 1, .info = &info, .runtime = runtime, /* no data */
                                     .driver = driver, .driver_size = sizeof(driver), .total = total, .total_size = sizeof(total)};
    struct open_sync sync = {0};
    struct open_mutex open_mutex = {0};
    VkDeviceMemory memory;
    kmt objects[3];

    CHECK(p_vkAllocateMemory(device, &alloc, NULL, &memory));
    get_memory.memory = memory;
    CHECK(p_vkGetMemoryWin32HandleKHR(device, &get_memory, &resource.nt));
    CHECK(p_open_resource(&resource));
    CHECK(p_vkCreateSemaphore(device, &semaphore, NULL, &shared->semaphore));
    get_semaphore.semaphore = shared->semaphore;
    CHECK(p_vkGetSemaphoreWin32HandleKHR(device, &get_semaphore, &sync.nt));
    CHECK(p_open_sync(&sync));
    CHECK(p_create_mutex(&mutex));
    objects[0] = resource.resource;
    objects[1] = mutex.local;
    objects[2] = sync.sync;
    CHECK(p_share(3, objects, &attr, GENERIC_ALL, &import.handle));
    alloc.pNext = &import;
    CHECK(p_vkAllocateMemory(device, &alloc, NULL, &shared->memory));
    open_mutex.nt = import.handle;
    CHECK(p_open_mutex(&open_mutex));
    shared->other = open_mutex.mutex;
    return TRUE;
}

static LONG other_acquire(struct shared *shared, UINT64 key)
{
    LARGE_INTEGER timeout = {.QuadPart = 0};
    struct acquire args = {.local = shared->other, .key = key, .timeout = &timeout};
    LONG status = p_acquire(&args);
    if (!status) shared->fence = args.fence;
    return status;
}

static LONG other_release(struct shared *shared, UINT64 key)
{
    struct release args = {.local = shared->other, .key = key, .fence = shared->fence};
    return p_release(&args);
}

/* Does the fence reach the value that came with the mutex? Leaves the mutex as it was. */
static void show(const char *name, struct shared *shared)
{
    VkSemaphoreWaitInfo wait = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO, .semaphoreCount = 1,
                                .pSemaphores = &shared->semaphore, .pValues = &shared->fence};
    uint64_t counter = 0;
    UINT64 key;
    VkResult vr;

    for (key = 0; key < 3; ++key) if (!other_acquire(shared, key)) break;
    if (key == 3) { printf(" %s=locked", name); return; }
    vr = p_vkWaitSemaphores(device, &wait, MS_TO_NS(WAIT_MS));
    p_vkGetSemaphoreCounterValue(device, shared->semaphore, &counter);
    printf(" %s=key%d,fence%ld,counter%ld,%s", name, (int)key, (long)shared->fence, (long)counter,
           vr == VK_SUCCESS ? "signaled" : vr == VK_TIMEOUT ? "NEVER_SIGNALED" : "error");
    if (other_release(shared, key)) printf(",release_failed");
}

struct batch { uint32_t acquire, release; struct shared *shared[2]; uint64_t from, to; uint32_t timeout; };

/* Submit empty batches that acquire and release the first mutexes of their lists. */
static VkResult submit(struct batch *batches, uint32_t count, VkFence fence)
{
    VkWin32KeyedMutexAcquireReleaseInfoKHR infos[2];
    VkDeviceMemory memory[2][2];
    uint64_t from[2][2], to[2][2];
    uint32_t timeouts[2][2], i, j;
    VkSubmitInfo submits[2];
    VkSubmitInfo2 submits2[2];

    memset(infos, 0, sizeof(infos));
    memset(submits, 0, sizeof(submits));
    memset(submits2, 0, sizeof(submits2));
    for (i = 0; i < count; ++i)
    {
        for (j = 0; j < 2; ++j)
        {
            memory[i][j] = batches[i].shared[j] ? batches[i].shared[j]->memory : VK_NULL_HANDLE;
            from[i][j] = batches[i].from;
            to[i][j] = batches[i].to;
            timeouts[i][j] = batches[i].timeout;
        }
        infos[i].sType = VK_STRUCTURE_TYPE_WIN32_KEYED_MUTEX_ACQUIRE_RELEASE_INFO_KHR;
        infos[i].acquireCount = batches[i].acquire;
        infos[i].pAcquireSyncs = memory[i];
        infos[i].pAcquireKeys = from[i];
        infos[i].pAcquireTimeouts = timeouts[i];
        infos[i].releaseCount = batches[i].release;
        infos[i].pReleaseSyncs = memory[i];
        infos[i].pReleaseKeys = to[i];
        submits[i].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submits[i].pNext = &infos[i];
        submits2[i].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
        submits2[i].pNext = &infos[i];
    }
    return path == 1 ? p_vkQueueSubmit(queue, count, submits, fence) : p_vkQueueSubmit2(queue, count, submits2, fence);
}

static VkFence create_fence(void)
{
    VkFenceCreateInfo info = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkFence fence = VK_NULL_HANDLE;
    p_vkCreateFence(device, &info, NULL, &fence);
    return fence;
}

static const char *done(VkFence fence)
{
    VkResult vr = p_vkWaitForFences(device, 1, &fence, VK_TRUE, MS_TO_NS(WAIT_MS));
    return vr == VK_SUCCESS ? "done" : vr == VK_TIMEOUT ? "STUCK" : "error";
}

/* The next user of the mutex does nothing wrong. If it is stuck, signal the fence to free the queue. */
static void next_user(struct shared *shared, uint64_t from)
{
    struct batch batch = {1, 1, {shared}, from, 2, 500};
    VkSemaphoreSignalInfo signal = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO, .semaphore = shared->semaphore,
                                    .value = shared->fence};
    VkFence fence = create_fence();
    VkResult vr = submit(&batch, 1, fence);
    const char *result;

    printf(" next_submit=%d", vr);
    if (vr) return;
    printf(" next_user=%s", result = done(fence));
    if (strcmp(result, "STUCK")) return;
    printf(" rescue=%d", p_vkSignalSemaphore(device, &signal));
    printf(" after_rescue=%s", done(fence));
}

static const struct { const char *name, *usage; } cases[] =
{
    {"control_one_batch", "ordinary"},
    {"control_two_batches", "ordinary"},
    {"control_timeout_first_batch", "ordinary"},
    {"timeout_second_batch", "ordinary"},
    {"release_not_owned", "not_owned"},
};

static int run(int number)
{
    struct shared a = {0}, b = {0};
    struct batch batches[2] = {{2, 2, {&a, &b}, 0, 1, 500}, {0}};
    VkFence fence;
    uint32_t count = 1;
    LONG status;
    VkResult vr;

    if (!load_kmt() || !load_vulkan() || !create_shared(&a) || !create_shared(&b)) return 3;
    fence = create_fence();
    printf("case=%s usage=%s path=%s", cases[number].name, cases[number].usage, path == 1 ? "vkQueueSubmit" : "vkQueueSubmit2");

    if (number == 1 || number == 3)
    {
        /* first A, then B, each complete in its own batch */
        batches[0] = (struct batch){1, 1, {&a}, 0, 1, 500};
        batches[1] = (struct batch){1, 1, {&b}, 0, 1, 500};
        count = 2;
    }
    if (number == 4) batches[0].acquire = 1; /* releases B too, which it never acquired */
    if (number >= 2 && other_acquire(&b, 0)) return 3; /* somebody else holds B */

    vr = submit(batches, count, fence);
    printf(" submit=%d", vr);
    if (!vr) printf(" gpu=%s", done(fence));
    if (number >= 2 && (status = other_release(&b, 0))) printf(" b_holder_release=%#lx", status);
    show("a", &a);
    show("b", &b);
    next_user(&a, vr && (number == 2) ? 0 : 1);
    printf("\n");
    return 0;
}

int main(int argc, char **argv)
{
    int i, failed = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc == 3)
    {
        path = atoi(argv[2]);
        i = run(atoi(argv[1]));
        /* a stuck queue must not keep the process */
        TerminateProcess(GetCurrentProcess(), i);
    }
    for (path = 1; path <= 2; ++path)
        for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i)
        {
            STARTUPINFOA startup = {.cb = sizeof(startup)};
            PROCESS_INFORMATION info;
            char line[MAX_PATH + 32];
            DWORD code = 0;
            snprintf(line, sizeof(line), "\"%s\" %d %d", argv[0], i, path);
            if (!CreateProcessA(NULL, line, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &info)) return 2;
            if (WaitForSingleObject(info.hProcess, CASE_MS))
            {
                TerminateProcess(info.hProcess, 99);
                WaitForSingleObject(info.hProcess, 5000);
            }
            GetExitCodeProcess(info.hProcess, &code);
            if (code) { printf(" case=%s path=%d exit=%#lx%s\n", cases[i].name, path, code, code == 99 ? " KILLED_BY_WATCHDOG" : ""); failed = 1; }
            CloseHandle(info.hThread);
            CloseHandle(info.hProcess);
        }
    printf("finished\n");
    return failed;
}
