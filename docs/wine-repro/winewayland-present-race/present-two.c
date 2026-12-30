/* Two swapchains in one vkQueuePresentKHR(). Does the result of one change what happens with the other?
 *
 * present-two.exe        present-two.py looks at the screen. Doesn't need a build with a test patch.
 *
 * Window A is on the left, window B on the right. In each case B gets its first image from a new surface, blue on the green one that is
 * shown, in the same call as an image of A. A is right, an old swapchain (Mesa: VK_ERROR_OUT_OF_DATE_KHR), of another size than its
 * window, or its window is gone. B has to be blue in all of them, with pResults and without. Then the other way round: B is the old one and
 * has to stay green, A has to be blue.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#define FUNCS X(vkCreateInstance) X(vkEnumeratePhysicalDevices) X(vkCreateDevice) X(vkGetDeviceQueue) \
    X(vkCreateWin32SurfaceKHR) X(vkCreateSwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit) \
    X(vkQueueWaitIdle) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdPipelineBarrier) \
    X(vkCmdClearColorImage) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences)
#define X(name) static PFN_##name p_##name;
FUNCS
#undef X

#define CHECK(call) do { VkResult res = (call); if (res < 0) { printf("INVALID %s: %d\n", #call, res); fflush(stdout); ExitProcess(2); } } while (0)
#define WIDTH 200
#define HEIGHT 150

static VkInstance instance;
static VkDevice device;
static VkQueue queue;
static VkCommandPool pool;
static VkFence fence;
static HWND window;

struct chain { VkSurfaceKHR surface; VkSwapchainKHR swapchain; VkImage images[16]; uint32_t index; };

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_PAINT && hwnd == window)
    {
        static const RECT marker = {0, 0, 16, 16};
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        HBRUSH brush = CreateSolidBrush(RGB(250, 250, 0));
        FillRect(hdc, &marker, brush);
        DeleteObject(brush);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static void pump(DWORD ms)
{
    DWORD start = GetTickCount();
    MSG msg;
    do { while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg); Sleep(5); } while (GetTickCount() - start < ms);
}

static void create_surface(struct chain *chain, HWND hwnd)
{
    VkWin32SurfaceCreateInfoKHR info = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR, NULL, 0, GetModuleHandleA(NULL), hwnd};
    CHECK(p_vkCreateWin32SurfaceKHR(instance, &info, NULL, &chain->surface));
}

static void create(struct chain *chain, VkSwapchainKHR old)
{
    VkSwapchainCreateInfoKHR info = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, NULL, 0, chain->surface, 4, VK_FORMAT_B8G8R8A8_UNORM,
        VK_COLOR_SPACE_SRGB_NONLINEAR_KHR, {WIDTH, HEIGHT}, 1, VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_SHARING_MODE_EXCLUSIVE, 0, NULL,
        VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR, VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_PRESENT_MODE_FIFO_KHR, TRUE, old};
    uint32_t count = ARRAYSIZE(chain->images);
    CHECK(p_vkCreateSwapchainKHR(device, &info, NULL, &chain->swapchain));
    CHECK(p_vkGetSwapchainImagesKHR(device, chain->swapchain, &count, chain->images));
}

static void acquire(struct chain *chain, BOOL blue)
{
    VkClearColorValue color = {{0, blue ? 0 : 200 / 255.0f, blue ? 220 / 255.0f : 0, 1}};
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
    CHECK(p_vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE));
    CHECK(p_vkQueueWaitIdle(queue));
}

static VkResult present(struct chain *a, struct chain *b, VkResult *results)
{
    VkSwapchainKHR swapchains[2] = {a->swapchain, b ? b->swapchain : VK_NULL_HANDLE};
    uint32_t indices[2] = {a->index, b ? b->index : 0};
    VkPresentInfoKHR info = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, NULL, 0, NULL, b ? 2 : 1, swapchains, indices, results};
    return p_vkQueuePresentKHR(queue, &info);
}

/* a surface with green images on the window */
static void show_green(struct chain *chain, HWND hwnd)
{
    int i;
    create_surface(chain, hwnd);
    create(chain, VK_NULL_HANDLE);
    for (i = 0; i < 3; i++) { acquire(chain, FALSE); present(chain, NULL, NULL); pump(40); }
}

enum kind { GOOD, OLD, OTHER_SIZE, GONE, KINDS };
static const char *kinds[] = {"right", "of an old swapchain", "of another size", "of a window that is gone"};

static HWND child(int x)
{
    return CreateWindowA("present-two", "", WS_CHILD | WS_VISIBLE, x, 40, WIDTH, HEIGHT, window, 0, 0, 0);
}

static BOOL run(int number, enum kind kind, BOOL with_results, BOOL turned)
{
    /* first the one that may fail, then the one that has to work */
    int x[2] = {turned ? 280 : 40, turned ? 40 : 280};
    struct chain old[2] = {{0}}, odd = {0}, good = {0}, next = {0};
    HWND hwnd[2] = {child(x[0]), child(x[1])};
    VkResult results[2] = {99, 99}, res;
    char line[16];

    pump(100);
    show_green(&old[0], hwnd[0]);
    show_green(&old[1], hwnd[1]);
    create_surface(&good, hwnd[1]);
    create(&good, VK_NULL_HANDLE);
    /* the new surface has taken the picture away, that isn't what is tested here */
    acquire(&old[1], FALSE); present(&old[1], NULL, NULL);
    acquire(&good, TRUE);

    odd = old[0];
    acquire(&odd, FALSE);
    if (kind == OLD) { next = odd; create(&next, odd.swapchain); }
    if (kind == OTHER_SIZE) SetWindowPos(hwnd[0], 0, 0, 0, WIDTH - 40, HEIGHT - 30, SWP_NOMOVE | SWP_NOZORDER);
    if (kind == GONE) DestroyWindow(hwnd[0]);
    pump(100);
    if (turned) res = present(&good, &odd, with_results ? results : NULL);
    else res = present(&odd, &good, with_results ? results : NULL);
    if (with_results && turned) { VkResult r = results[0]; results[0] = results[1]; results[1] = r; }
    pump(400);
    printf("LOOK %d %d %d %d %d image %s, %s, %s. Returned %d", number, x[1], 40, WIDTH, HEIGHT, kinds[kind],
           with_results ? "pResults" : "no pResults", turned ? "second in the call" : "first in the call", res);
    if (with_results) printf(", results %d and %d", results[0], results[1]);
    if (kind == OLD && res >= 0) printf(" INVALID, the old one didn't fail");
    printf("\n");
    fflush(stdout);
    if (!fgets(line, sizeof(line), stdin)) return FALSE;
    if (kind != GONE) DestroyWindow(hwnd[0]);
    DestroyWindow(hwnd[1]);
    pump(100);
    return TRUE;
}

int main(void)
{
    static const char *instance_ext[] = {"VK_KHR_surface", "VK_KHR_win32_surface"}, *device_ext[] = {"VK_KHR_swapchain"};
    VkInstanceCreateInfo instance_info = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, NULL, 0, NULL, 0, NULL, 2, instance_ext};
    static const float priority = 1;
    VkDeviceQueueCreateInfo queue_info = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, NULL, 0, 0, 1, &priority};
    VkDeviceCreateInfo device_info = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, NULL, 0, 1, &queue_info, 0, NULL, 1, device_ext};
    VkCommandPoolCreateInfo pool_info = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    VkFenceCreateInfo fence_info = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    HMODULE module = LoadLibraryA("vulkan-1.dll");
    WNDCLASSA wc = {0, window_proc, 0, 0, GetModuleHandleA(NULL), 0, 0, CreateSolidBrush(RGB(90, 90, 90)), 0, "present-two"};
    VkPhysicalDevice physical;
    uint32_t count = 1;
    int kind, i, number = 0;

#define X(name) if (!(p_##name = (void *)GetProcAddress(module, #name))) { printf("INVALID no %s\n", #name); return 2; }
    FUNCS
#undef X
    RegisterClassA(&wc);
    window = CreateWindowA("present-two", "present-two", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 60, 40, 560, 300, 0, 0, 0, 0);
    InvalidateRect(window, NULL, TRUE);
    pump(300);
    CHECK(p_vkCreateInstance(&instance_info, NULL, &instance));
    CHECK(p_vkEnumeratePhysicalDevices(instance, &count, &physical));
    CHECK(p_vkCreateDevice(physical, &device_info, NULL, &device));
    p_vkGetDeviceQueue(device, 0, 0, &queue);
    CHECK(p_vkCreateCommandPool(device, &pool_info, NULL, &pool));
    CHECK(p_vkCreateFence(device, &fence_info, NULL, &fence));
    printf("CASES %d\n", KINDS * 4);
    for (kind = 0; kind < KINDS; kind++)
        for (i = 0; i < 4; i++)
            if (!run(++number, kind, i & 1, i >> 1)) return 2;
    return 0;
}
