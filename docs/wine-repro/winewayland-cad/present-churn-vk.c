/*
 * present-churn-vk: window changes while a Vulkan child window presents from
 * another thread, as vkd3d-proton does. Only for Wine's Wayland driver: it
 * looks for invalid subsurface requests, not at pixels; on Windows it runs
 * and exits.
 *
 * Cross review of winewayland-client-subsurface-zorder (2026-12-09):
 * (1) hiding a window destroys its client wl_subsurface while another thread
 * may be stacking it; (2) when the owner's surface is made again (the owner
 * hidden and shown), an owned window kept a subsurface of the old surface,
 * and a place_above from it is a protocol error that ends the connection.
 *
 * A top-level window with child C (one Vulkan swap chain, presenting green
 * and blue from a second thread without waiting for the screen), two owned
 * popups P1 and P2 over C (not activated, so the Wayland driver makes them
 * subsurfaces of the owner) and P3, owned by P1 (AutoCAD's command line
 * strip owns popups too). For SECONDS seconds (default 6), every 15 ms the
 * main thread shows or hides C; every 10th step (5, 15, ...) it raises P1
 * or P2 with HWND_TOP and moves the other one and P3 by a pixel without
 * changing the z-order and repaints both; every 40th step it activates P1, which makes it a
 * managed window (an xdg_toplevel), and on the next step activates the
 * top-level window and shows P1 again without activation (a subsurface
 * again): each change of role gives P1 a new surface, while P3 keeps its
 * subsurface of P1's old surface until it is moved.
 * Then, for ROUNDS rounds while C keeps presenting (each present restacks
 * the top-level window's subsurfaces), P1 is activated once more, hidden,
 * put below or above P2 (alternately) and shown without activation, which
 * makes its subsurface again; after 80 ms the main thread writes
 * "churn-order: XL XU round N" to stderr, where XL and XU are the horizontal
 * offsets of the lower and the upper of P1 and P2 in the Win32 z-order,
 * relative to the top-level window (cross review of v2: a subsurface made
 * after the owner had restacked could stay on top).
 * Run under WAYLAND_DEBUG=1 (stderr, which also gets the churn-order lines)
 * and check the log with wl-stack.py --errors-only --order.
 *
 * Original, AI-assisted (Claude), LGPL-2.1-or-later. The Vulkan setup is
 * the one of present-stack-vk.c in this directory. vulkan-1.dll is loaded
 * at run time.
 *
 * Usage: present-churn-vk.exe [SECONDS [ROUNDS]] (defaults 6 and 12)
 */
#define VK_USE_PLATFORM_WIN32_KHR
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VK_FUNCS \
    X(vkCreateInstance) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) \
    X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceQueueFamilyProperties) \
    X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
    X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) \
    X(vkCreateDevice) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) \
    X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) \
    X(vkQueuePresentKHR) X(vkQueueSubmit) X(vkCreateCommandPool) X(vkDestroyCommandPool) \
    X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) \
    X(vkResetCommandBuffer) X(vkCmdPipelineBarrier) X(vkCmdClearColorImage) \
    X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateFence) X(vkDestroyFence) \
    X(vkWaitForFences) X(vkResetFences) X(vkDeviceWaitIdle) X(vkGetPhysicalDeviceSurfacePresentModesKHR)

#define X(name) static PFN_##name p##name;
VK_FUNCS
#undef X

static PFN_vkGetInstanceProcAddr get_proc;
static VkInstance instance;
static VkPhysicalDevice physical_device;
static VkDevice device;
static VkQueue queue;
static uint32_t family = UINT32_MAX;

struct chain
{
    HWND hwnd;
    VkSurfaceKHR surface;
    VkSwapchainKHR swapchain;
    VkImage images[8];
    uint32_t image_count;
    VkCommandPool pool;
    VkCommandBuffer cmd;
    VkSemaphore acquired, rendered[8];
    VkFence fence;
    unsigned int frames;
};

static struct chain a;
static HWND top, child, popups[3];
static volatile LONG stop, presents, present_errors;

static const float green[4] = {0.1f, 0.7f, 0.1f, 1.0f};
static const float blue[4] = {0.1f, 0.2f, 0.9f, 1.0f};

static int fail(const char *what, int code)
{
    printf("FAIL %s %d\n", what, code);
    fflush(stdout);
    return 1;
}

static int init_instance(void)
{
    static const char *exts[] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
    VkApplicationInfo app;
    VkInstanceCreateInfo ici;
    HMODULE vulkan;
    VkResult vr;

    if (!(vulkan = LoadLibraryA("vulkan-1.dll"))) return fail("no vulkan-1.dll", (int)GetLastError());
    get_proc = (PFN_vkGetInstanceProcAddr)(void *)GetProcAddress(vulkan, "vkGetInstanceProcAddr");
    if (!get_proc) return fail("no vkGetInstanceProcAddr", 0);
    pvkCreateInstance = (PFN_vkCreateInstance)get_proc(NULL, "vkCreateInstance");
    memset(&app, 0, sizeof(app));
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "present-churn-vk";
    app.apiVersion = VK_API_VERSION_1_1;
    memset(&ici, 0, sizeof(ici));
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = 2;
    ici.ppEnabledExtensionNames = exts;
    if ((vr = pvkCreateInstance(&ici, NULL, &instance))) return fail("vkCreateInstance", vr);
#define X(name) if (!(p##name = (PFN_##name)get_proc(instance, #name))) return fail("no " #name, 0);
    VK_FUNCS
#undef X
    return 0;
}

/* picks the device and queue with the first surface */
static int init_device(VkSurfaceKHR surface)
{
    static const char *exts[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkPhysicalDevice devices[8];
    VkPhysicalDeviceProperties props;
    VkQueueFamilyProperties families[16];
    VkDeviceQueueCreateInfo qci;
    VkDeviceCreateInfo dci;
    uint32_t count = ARRAYSIZE(devices), fcount, i, j;
    float priority = 1.0f;
    VkResult vr;

    if ((vr = pvkEnumeratePhysicalDevices(instance, &count, devices)) < 0 || !count)
        return fail("vkEnumeratePhysicalDevices", vr);
    for (i = 0; i < count && family == UINT32_MAX; i++)
    {
        fcount = ARRAYSIZE(families);
        pvkGetPhysicalDeviceQueueFamilyProperties(devices[i], &fcount, families);
        for (j = 0; j < fcount; j++)
        {
            VkBool32 supported = VK_FALSE;
            if (!(families[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
            pvkGetPhysicalDeviceSurfaceSupportKHR(devices[i], j, surface, &supported);
            if (!supported) continue;
            physical_device = devices[i];
            family = j;
            break;
        }
    }
    if (family == UINT32_MAX) return fail("no queue family that presents to the window", 0);
    pvkGetPhysicalDeviceProperties(physical_device, &props);
    printf("device %s, queue family %u\n", props.deviceName, family);
    memset(&qci, 0, sizeof(qci));
    qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueFamilyIndex = family;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;
    memset(&dci, 0, sizeof(dci));
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = exts;
    if ((vr = pvkCreateDevice(physical_device, &dci, NULL, &device))) return fail("vkCreateDevice", vr);
    pvkGetDeviceQueue(device, family, 0, &queue);
    return 0;
}

static int chain_create(struct chain *c, HWND hwnd)
{
    VkWin32SurfaceCreateInfoKHR sci;
    VkSurfaceCapabilitiesKHR caps;
    VkSurfaceFormatKHR formats[64];
    VkSwapchainCreateInfoKHR swci;
    VkCommandPoolCreateInfo pci;
    VkCommandBufferAllocateInfo cbai;
    VkSemaphoreCreateInfo semi;
    VkFenceCreateInfo fci;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkBool32 supported = VK_FALSE;
    uint32_t count, i;
    VkResult vr;

    memset(c, 0, sizeof(*c));
    c->hwnd = hwnd;
    memset(&sci, 0, sizeof(sci));
    sci.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    sci.hinstance = GetModuleHandleA(NULL);
    sci.hwnd = hwnd;
    if ((vr = pvkCreateWin32SurfaceKHR(instance, &sci, NULL, &c->surface))) return fail("vkCreateWin32SurfaceKHR", vr);
    if (!device && init_device(c->surface)) return 1;
    pvkGetPhysicalDeviceSurfaceSupportKHR(physical_device, family, c->surface, &supported);
    if (!supported) return fail("queue family does not present to the second window", 0);

    if ((vr = pvkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, c->surface, &caps)))
        return fail("vkGetPhysicalDeviceSurfaceCapabilitiesKHR", vr);
    count = ARRAYSIZE(formats);
    if ((vr = pvkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, c->surface, &count, formats)) < 0 || !count)
        return fail("vkGetPhysicalDeviceSurfaceFormatsKHR", vr);
    for (i = 0; i < count; i++)
        if (formats[i].format == VK_FORMAT_B8G8R8A8_UNORM) format = formats[i].format;
    if (format == VK_FORMAT_UNDEFINED) return fail("no VK_FORMAT_B8G8R8A8_UNORM", (int)count);
    if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT))
        return fail("swap chain images cannot be transfer destinations", (int)caps.supportedUsageFlags);

    memset(&swci, 0, sizeof(swci));
    swci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swci.surface = c->surface;
    swci.minImageCount = caps.minImageCount < 2 ? 2 : caps.minImageCount;
    if (caps.maxImageCount && swci.minImageCount > caps.maxImageCount) swci.minImageCount = caps.maxImageCount;
    swci.imageFormat = format;
    swci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    swci.imageExtent = caps.currentExtent;
    if (swci.imageExtent.width == UINT32_MAX)
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        swci.imageExtent.width = rc.right;
        swci.imageExtent.height = rc.bottom;
    }
    swci.imageArrayLayers = 1;
    swci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    swci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    swci.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    swci.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)
            ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    /* not FIFO: a hidden window's surface gets no frame callbacks, and the
     * presenting thread must not block while the window is hidden */
    swci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    {
        VkPresentModeKHR modes[16];
        uint32_t mcount = ARRAYSIZE(modes);
        if (pvkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, c->surface, &mcount, modes) >= 0)
            for (i = 0; i < mcount; i++)
                if (modes[i] == VK_PRESENT_MODE_MAILBOX_KHR ||
                    (modes[i] == VK_PRESENT_MODE_IMMEDIATE_KHR && swci.presentMode == VK_PRESENT_MODE_FIFO_KHR))
                    swci.presentMode = modes[i];
    }
    swci.clipped = VK_TRUE;
    if ((vr = pvkCreateSwapchainKHR(device, &swci, NULL, &c->swapchain))) return fail("vkCreateSwapchainKHR", vr);
    c->image_count = ARRAYSIZE(c->images);
    if ((vr = pvkGetSwapchainImagesKHR(device, c->swapchain, &c->image_count, c->images)) < 0)
        return fail("vkGetSwapchainImagesKHR", vr);

    memset(&pci, 0, sizeof(pci));
    pci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = family;
    if ((vr = pvkCreateCommandPool(device, &pci, NULL, &c->pool))) return fail("vkCreateCommandPool", vr);
    memset(&cbai, 0, sizeof(cbai));
    cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool = c->pool;
    cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = 1;
    if ((vr = pvkAllocateCommandBuffers(device, &cbai, &c->cmd))) return fail("vkAllocateCommandBuffers", vr);
    memset(&semi, 0, sizeof(semi));
    semi.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    if ((vr = pvkCreateSemaphore(device, &semi, NULL, &c->acquired))) return fail("vkCreateSemaphore", vr);
    /* one per image: a semaphore a present waits for is used again only
     * once its image was acquired again */
    for (i = 0; i < c->image_count; i++)
        if ((vr = pvkCreateSemaphore(device, &semi, NULL, &c->rendered[i]))) return fail("vkCreateSemaphore", vr);
    memset(&fci, 0, sizeof(fci));
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    if ((vr = pvkCreateFence(device, &fci, NULL, &c->fence))) return fail("vkCreateFence", vr);
    printf("swap chain on %p: %ux%u, %u images, present mode %d\n", hwnd, swci.imageExtent.width,
           swci.imageExtent.height, c->image_count, swci.presentMode);
    fflush(stdout);
    return 0;
}

static void chain_destroy(struct chain *c)
{
    if (!device) return;
    pvkDeviceWaitIdle(device);
    if (c->fence) pvkDestroyFence(device, c->fence, NULL);
    for (uint32_t i = 0; i < c->image_count; i++)
        if (c->rendered[i]) pvkDestroySemaphore(device, c->rendered[i], NULL);
    if (c->acquired) pvkDestroySemaphore(device, c->acquired, NULL);
    if (c->pool) pvkDestroyCommandPool(device, c->pool, NULL);
    if (c->swapchain) pvkDestroySwapchainKHR(device, c->swapchain, NULL);
    if (c->surface) pvkDestroySurfaceKHR(instance, c->surface, NULL);
    memset(c, 0, sizeof(*c));
}

static void barrier(VkCommandBuffer cmd, VkImage image, VkImageLayout from, VkImageLayout to,
                    VkAccessFlags src, VkAccessFlags dst)
{
    VkImageMemoryBarrier m;

    memset(&m, 0, sizeof(m));
    m.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    m.srcAccessMask = src;
    m.dstAccessMask = dst;
    m.oldLayout = from;
    m.newLayout = to;
    m.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image;
    m.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    m.subresourceRange.levelCount = 1;
    m.subresourceRange.layerCount = 1;
    pvkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
                          VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                          0, 0, NULL, 0, NULL, 1, &m);
}

static void chain_present(struct chain *c, const float colour[4])
{
    VkPipelineStageFlags stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkCommandBufferBeginInfo begin;
    VkImageSubresourceRange range;
    VkClearColorValue clear;
    VkSubmitInfo submit;
    VkPresentInfoKHR present;
    uint32_t index;
    VkResult vr;

    pvkWaitForFences(device, 1, &c->fence, VK_TRUE, UINT64_MAX);
    /* a timeout, not UINT64_MAX: the window may be hidden */
    if ((vr = pvkAcquireNextImageKHR(device, c->swapchain, 100000000, c->acquired, VK_NULL_HANDLE, &index)))
    {
        if (vr != VK_SUBOPTIMAL_KHR) { InterlockedIncrement(&present_errors); Sleep(5); return; }
    }
    pvkResetFences(device, 1, &c->fence);
    memset(&begin, 0, sizeof(begin));
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    pvkResetCommandBuffer(c->cmd, 0);
    pvkBeginCommandBuffer(c->cmd, &begin);
    barrier(c->cmd, c->images[index], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            0, VK_ACCESS_TRANSFER_WRITE_BIT);
    memcpy(clear.float32, colour, sizeof(clear.float32));
    memset(&range, 0, sizeof(range));
    range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    range.levelCount = 1;
    range.layerCount = 1;
    pvkCmdClearColorImage(c->cmd, c->images[index], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1, &range);
    barrier(c->cmd, c->images[index], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            VK_ACCESS_TRANSFER_WRITE_BIT, 0);
    pvkEndCommandBuffer(c->cmd);
    memset(&submit, 0, sizeof(submit));
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &c->acquired;
    submit.pWaitDstStageMask = &stage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &c->cmd;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &c->rendered[index];
    pvkQueueSubmit(queue, 1, &submit, c->fence);
    memset(&present, 0, sizeof(present));
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &c->rendered[index];
    present.swapchainCount = 1;
    present.pSwapchains = &c->swapchain;
    present.pImageIndices = &index;
    if ((vr = pvkQueuePresentKHR(queue, &present)) < 0) InterlockedIncrement(&present_errors);
    else InterlockedIncrement(&presents);
}

static DWORD WINAPI present_thread(void *arg)
{
    unsigned int n = 0;

    while (!stop)
    {
        chain_present(&a, (n++ & 1) ? blue : green);
        Sleep(2);
    }
    return 0;
}

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_ERASEBKGND && hwnd == child) return 1;
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static void pump(void)
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

static void wait_pumping(DWORD ms)
{
    DWORD start = GetTickCount();
    while (GetTickCount() - start < ms)
    {
        pump();
        Sleep(5);
    }
}

/* TRUE if P1 is above P2 in the Win32 z-order */
static BOOL p1_above_p2(void)
{
    HWND hwnd;
    for (hwnd = GetTopWindow(NULL); hwnd; hwnd = GetWindow(hwnd, GW_HWNDNEXT))
    {
        if (hwnd == popups[0]) return TRUE;
        if (hwnd == popups[1]) return FALSE;
    }
    return FALSE;
}

int main(int argc, char **argv)
{
    int seconds = argc > 1 ? atoi(argv[1]) : 6, rounds = argc > 2 ? atoi(argv[2]) : 12;
    unsigned int step = 0, hides = 0, roles = 0, raises = 0, below = 0;
    RECT rect_top, rect_p[2];
    WNDCLASSA wc;
    HANDLE thread;
    DWORD start;
    POINT pos;
    int i;

    if (seconds <= 0) seconds = 6;
    if (rounds < 0) rounds = 12;
    SetProcessDPIAware();
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = GetStockObject(GRAY_BRUSH);
    wc.lpszClassName = "present_churn_vk";
    RegisterClassA(&wc);

    top = CreateWindowA("present_churn_vk", "present-churn-vk", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                        100, 100, 640, 480, NULL, NULL, wc.hInstance, NULL);
    if (!top) return fail("CreateWindow top", (int)GetLastError());
    child = CreateWindowA("present_churn_vk", "C", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                          40, 40, 560, 360, top, NULL, wc.hInstance, NULL);
    if (!child) return fail("CreateWindow child", (int)GetLastError());
    ShowWindow(top, SW_SHOW);
    UpdateWindow(top);
    for (i = 0; i < 3; i++)
    {
        static const char *names[] = {"P1", "P2", "P3"};
        pos.x = 120 + 60 * i;
        pos.y = 120 + 40 * i;
        ClientToScreen(top, &pos);
        popups[i] = CreateWindowExA(0, "present_churn_vk", names[i], WS_POPUP | WS_BORDER,
                                    pos.x, pos.y, 200, 120, i == 2 ? popups[0] : top, NULL, wc.hInstance, NULL);
        if (!popups[i]) return fail("CreateWindow popup", (int)GetLastError());
        SetWindowPos(popups[i], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
    pump();

    if (init_instance() || chain_create(&a, child)) return 1;
    if (!(thread = CreateThread(NULL, 0, present_thread, NULL, 0, NULL))) return fail("CreateThread", (int)GetLastError());

    start = GetTickCount();
    while (GetTickCount() - start < (DWORD)seconds * 1000)
    {
        step++;
        if (step % 40 == 0)
        {
            SetWindowPos(popups[0], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            SetActiveWindow(popups[0]);
            roles++;
        }
        else if (step % 40 == 1 && step > 1)
        {
            SetActiveWindow(top);
            ShowWindow(popups[0], SW_HIDE);
            SetWindowPos(popups[0], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        }
        else
        {
            ShowWindow(child, (step & 1) ? SW_HIDE : SW_SHOWNA);
            if (step & 1) hides++;
        }
        if (step % 10 == 5)
        {
            HWND raise = popups[(step / 10) & 1], other = popups[!((step / 10) & 1)];
            RECT rect;

            SetWindowPos(raise, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            GetWindowRect(other, &rect);
            SetWindowPos(other, NULL, rect.left + ((step / 20) & 1 ? 1 : -1), rect.top, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            GetWindowRect(popups[2], &rect);
            SetWindowPos(popups[2], NULL, rect.left + ((step / 20) & 1 ? 1 : -1), rect.top, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            /* a repaint flushes the window surface, which reconfigures the subsurface */
            RedrawWindow(other, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
            RedrawWindow(popups[2], NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
            raises++;
        }
        pump();
        Sleep(15);
    }
    ShowWindow(child, SW_SHOWNA);
    pump();

    for (i = 0; i < rounds; i++)
    {
        BOOL above;

        SetWindowPos(popups[0], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        SetActiveWindow(popups[0]);
        wait_pumping(20);
        SetActiveWindow(top);
        ShowWindow(popups[0], SW_HIDE);
        SetWindowPos(popups[0], (i & 1) ? HWND_TOP : popups[1], 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        SetWindowPos(popups[0], NULL, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        wait_pumping(80);
        above = p1_above_p2();
        if (!above) below++;
        GetWindowRect(top, &rect_top);
        GetWindowRect(popups[0], &rect_p[0]);
        GetWindowRect(popups[1], &rect_p[1]);
        /* one WriteFile: stderr through the C runtime can reach the file in
         * pieces, and the Wayland debug lines of other threads land in
         * between (seen in CI) */
        {
            char line[96];
            DWORD written;
            int len = snprintf(line, sizeof(line), "\nchurn-order: %ld %ld round %d\n",
                               rect_p[above].left - rect_top.left,
                               rect_p[!above].left - rect_top.left, i + 1);
            WriteFile(GetStdHandle(STD_ERROR_HANDLE), line, len, &written, NULL);
        }
    }

    stop = 1;
    WaitForSingleObject(thread, INFINITE);
    printf("churn: %u steps, child hidden %u times, P1 activated %u times, %u popup raises; "
           "%ld presents, %ld present or acquire errors; %d order rounds, P1 below P2 in %u\n",
           step, hides, roles, raises, presents, present_errors, rounds, below);
    fflush(stdout);
    chain_destroy(&a);
    if (device) pvkDestroyDevice(device, NULL);
    if (instance) pvkDestroyInstance(instance, NULL);
    DestroyWindow(popups[2]);
    for (i = 0; i < 2; i++) DestroyWindow(popups[i]);
    DestroyWindow(top);
    return 0;
}
