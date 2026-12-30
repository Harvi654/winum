/* Two threads give images of different sizes to one surface, from an old and a new swapchain.
 *
 * present-overlap.exe FILE       FILE is the one that WINUM_PRESENT_TEST names for Wine
 *
 * Needs a build with patches/debug/winewayland-present-test: the present of the old swapchain waits before it reaches the host, and
 * the one of the new swapchain, which is larger, is done in between. The window is cut by its parent. If the part of the larger image is asked for
 * when the smaller one is committed, the compositor ends the connection, and the program with it.
 *
 * Vulkan allows this with two queues: an image that was acquired from a retired swapchain may still be presented, and the swapchains and the
 * queues are what has to be synchronized. With a single queue the program has to do it one after the other. The test uses one queue if there is only one. The
 * host doesn't get the two calls at the same time then either, the first one waits in Wine.
 *
 * present-overlap.exe FILE failed
 *
 * Two surfaces of one window, one after the other. The first image of the second one fails. The picture of the first one has to stay
 * then, as nothing else was shown. present-failed.py looks at the screen.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#define FUNCS X(vkCreateInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkCreateDevice) X(vkGetDeviceQueue) \
    X(vkCreateWin32SurfaceKHR) X(vkCreateSwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit) \
    X(vkQueueWaitIdle) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdPipelineBarrier) \
    X(vkCmdClearColorImage) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkGetPhysicalDeviceSurfaceSupportKHR)
#define X(name) static PFN_##name p_##name;
FUNCS
#undef X

#define CHECK(call) do { VkResult res = (call); if (res < 0) { printf("INVALID %s: %d\n", #call, res); fflush(stdout); ExitProcess(2); } } while (0)

static VkDevice device;
static VkQueue queues[2];
static VkCommandPool pool;
static VkFence fence;
static VkSurfaceKHR surface;

struct chain { VkSwapchainKHR swapchain; VkImage images[16]; uint32_t index; VkQueue queue; VkResult result; };

static void pump(DWORD ms)
{
    DWORD start = GetTickCount();
    MSG msg;
    do { while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg); Sleep(5); } while (GetTickCount() - start < ms);
}

static void hook(const char *name, const char *text)
{
    static int count;
    FILE *file = fopen(name, "w");
    if (!file) { printf("INVALID can't write\n"); ExitProcess(2); }
    fprintf(file, "%s #%d", text, ++count);
    fclose(file);
}

static void create(struct chain *chain, int width, int height, VkSwapchainKHR old)
{
    VkSwapchainCreateInfoKHR info = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, NULL, 0, surface, 4, VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
        {width, height}, 1, VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_SHARING_MODE_EXCLUSIVE, 0, NULL, VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_PRESENT_MODE_FIFO_KHR, TRUE, old};
    uint32_t count = ARRAYSIZE(chain->images);

    CHECK(p_vkCreateSwapchainKHR(device, &info, NULL, &chain->swapchain));
    CHECK(p_vkGetSwapchainImagesKHR(device, chain->swapchain, &count, chain->images));
}

static VkClearColorValue color = {{0, 200 / 255.0f, 0, 1}};

/* takes an image and gives it the color, green if not changed */
static void acquire(struct chain *chain)
{
    VkCommandBufferAllocateInfo alloc = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, NULL, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
    VkCommandBufferBeginInfo begin = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    VkImageMemoryBarrier barrier = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, NULL, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkSubmitInfo submit = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    VkCommandBuffer cmd;

    CHECK(p_vkAcquireNextImageKHR(device, chain->swapchain, UINT64_MAX, VK_NULL_HANDLE, fence, &chain->index));
    CHECK(p_vkWaitForFences(device, 1, &fence, TRUE, UINT64_MAX));
    CHECK(p_vkResetFences(device, 1, &fence));
    CHECK(p_vkAllocateCommandBuffers(device, &alloc, &cmd));
    CHECK(p_vkBeginCommandBuffer(cmd, &begin));
    barrier.image = chain->images[chain->index];
    p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
    p_vkCmdClearColorImage(cmd, barrier.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &color, 1, &barrier.subresourceRange);
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = 0;
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    p_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
    CHECK(p_vkEndCommandBuffer(cmd));
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    CHECK(p_vkQueueSubmit(queues[0], 1, &submit, VK_NULL_HANDLE));
    CHECK(p_vkQueueWaitIdle(queues[0]));
}

static DWORD WINAPI present(void *arg)
{
    struct chain *chain = arg;
    VkPresentInfoKHR info = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, NULL, 0, NULL, 1, &chain->swapchain, &chain->index};
    chain->result = p_vkQueuePresentKHR(chain->queue, &info);
    return 0;
}

static DWORD WINAPI read_line(void *arg)
{
    char line[16];
    return fgets(line, sizeof(line), stdin) != NULL;
}

static void look(int number, const char *text)
{
    HANDLE thread;
    int i;

    pump(400);
    printf("LOOK %d %s\n", number, text);
    fflush(stdout);
    thread = CreateThread(NULL, 0, read_line, NULL, 0, NULL);
    for (i = 0; i < 200 && WaitForSingleObject(thread, 0); i++) pump(50);
    CloseHandle(thread);
}

static void paint(int green, int blue)
{
    color.float32[1] = green / 255.0f;
    color.float32[2] = blue / 255.0f;
}

/* surface is the first one of the window. What Windows does isn't measured, so LOOK 0 is only an observation. */
static int failed(const char *file, VkInstance instance, VkWin32SurfaceCreateInfoKHR *info)
{
    struct chain first = {0}, second = {0};
    int i;

    printf("CASES 4\n");
    first.queue = second.queue = queues[0];
    create(&first, 400, 300, VK_NULL_HANDLE);
    for (i = 0; i < 3; i++) { acquire(&first); present(&first); pump(50); }
    look(1, "green the first surface has an image");
    CHECK(p_vkCreateWin32SurfaceKHR(instance, info, NULL, &surface));
    look(0, "green the second surface was created, it has no image");
    create(&second, 400, 300, VK_NULL_HANDLE);
    acquire(&first); present(&first);
    look(2, "green the first surface has another image");
    paint(0, 220);
    acquire(&second);
    hook(file, "fail");
    present(&second);
    hook(file, "none");
    if (second.result >= 0) printf("INVALID the image didn't fail: %d\n", second.result);
    look(3, "green the first image of the second surface failed");
    create(&second, 400, 300, second.swapchain);
    for (i = 0; i < 3; i++) { acquire(&second); present(&second); pump(50); }
    look(4, "blue the second surface has an image");
    return 0;
}

/* present-failed.py finds the window by the yellow square */
static LRESULT CALLBACK window_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_PAINT && !(GetWindowLongA( hwnd, GWL_STYLE ) & WS_CHILD))
    {
        static const RECT marker = {0, 0, 16, 16};
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint( hwnd, &ps );
        HBRUSH brush = CreateSolidBrush( RGB(250, 250, 0) );
        FillRect( hdc, &marker, brush );
        DeleteObject( brush );
        EndPaint( hwnd, &ps );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

int main(int argc, char **argv)
{
    static const char *instance_ext[] = {"VK_KHR_surface", "VK_KHR_win32_surface"}, *device_ext[] = {"VK_KHR_swapchain"};
    VkInstanceCreateInfo instance_info = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, NULL, 0, NULL, 0, NULL, 2, instance_ext};
    static const float priorities[2] = {1, 1};
    VkDeviceQueueCreateInfo queue_info[2] = {{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, NULL, 0, 0, 1, priorities}, {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, NULL, 0, 0, 1, priorities}};
    VkDeviceCreateInfo device_info = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, NULL, 0, 1, queue_info, 0, NULL, 1, device_ext};
    VkCommandPoolCreateInfo pool_info = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    VkFenceCreateInfo fence_info = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkWin32SurfaceCreateInfoKHR surface_info = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR, NULL, 0, GetModuleHandleA(NULL)};
    VkQueueFamilyProperties families[16];
    HMODULE module = LoadLibraryA("vulkan-1.dll");
    WNDCLASSA wc = {0, window_proc, 0, 0, GetModuleHandleA(NULL), 0, 0, (HBRUSH)GetStockObject(GRAY_BRUSH), 0, "present-overlap"};
    struct chain small = {0}, large = {0};
    uint32_t count = 1, family_count = ARRAYSIZE(families), other = 0;
    HWND window, panel, child;
    VkPhysicalDevice physical;
    VkInstance instance;
    HANDLE thread;
    int i;

    if (argc < 2) { printf("INVALID no file\n"); return 2; }
#define X(name) if (!(p_##name = (void *)GetProcAddress(module, #name))) { printf("INVALID no %s\n", #name); return 2; }
    FUNCS
#undef X
    hook(argv[1], "none");
    RegisterClassA(&wc);
    window = CreateWindowA("present-overlap", "present-overlap", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 60, 40, 700, 520, 0, 0, 0, 0);
    panel = CreateWindowA("present-overlap", "", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 40, 40, 300, 250, window, 0, 0, 0);
    /* cut at the left and above, so that the part begins far in the image */
    child = CreateWindowA("present-overlap", "", WS_CHILD | WS_VISIBLE, -100, -50, 400, 300, panel, 0, 0, 0);
    pump(300);
    CHECK(p_vkCreateInstance(&instance_info, NULL, &instance));
    CHECK(p_vkEnumeratePhysicalDevices(instance, &count, &physical));
    p_vkGetPhysicalDeviceQueueFamilyProperties(physical, &family_count, families);
    surface_info.hwnd = child;
    CHECK(p_vkCreateWin32SurfaceKHR(instance, &surface_info, NULL, &surface));
    for (other = 1; other < family_count; other++)
    {
        VkBool32 supported = FALSE;
        p_vkGetPhysicalDeviceSurfaceSupportKHR(physical, other, surface, &supported);
        if (supported) break;
    }
    if (other < family_count)
    {
        queue_info[1].queueFamilyIndex = other;
        device_info.queueCreateInfoCount = 2;
    }
    else other = 0;
    CHECK(p_vkCreateDevice(physical, &device_info, NULL, &device));
    p_vkGetDeviceQueue(device, 0, 0, &queues[0]);
    p_vkGetDeviceQueue(device, other, 0, &queues[1]);
    printf("%s\n", other ? "two queues" : "one queue");
    CHECK(p_vkCreateCommandPool(device, &pool_info, NULL, &pool));
    CHECK(p_vkCreateFence(device, &fence_info, NULL, &fence));

    if (argc > 2) return failed(argv[1], instance, &surface_info);
    create(&small, 400, 300, VK_NULL_HANDLE);
    small.queue = queues[0];
    large.queue = queues[1];
    acquire(&small); present(&small);
    acquire(&small); present(&small);
    acquire(&small);
    SetWindowPos(child, 0, -500, -350, 900, 700, SWP_NOZORDER);
    pump(200);
    create(&large, 900, 700, small.swapchain);
    acquire(&large);

    hook(argv[1], "before 1200");
    thread = CreateThread(NULL, 0, present, &small, 0, NULL);
    pump(400);
    hook(argv[1], "none");
    present(&large);
    if (WaitForSingleObject(thread, 0) != WAIT_TIMEOUT) { printf("INVALID the first present didn't wait\n"); return 2; }
    WaitForSingleObject(thread, 5000);
    printf("old swapchain %d, new swapchain %d\n", small.result, large.result);
    fflush(stdout);
    for (i = 0; i < 3; i++) { acquire(&large); present(&large); pump(100); }
    printf("still connected, new swapchain %d\n", large.result);
    return 0;
}
