/*
 * present-stack-vk: two overlapping child windows of one top-level window,
 * each with its own Vulkan swap chain. Shows whether the child that is on
 * top in the Win32 z-order is also the one on screen.
 *
 * AutoCAD's orbit under winewayland (README "Issue 6", 2026-12-09):
 * during the orbit AutoCAD presents into a new child window of the drawing
 * view's size (moved with HWND_BOTTOM, then shown) and the frames do not
 * show. winewayland places every client (Vulkan) subsurface right above
 * the top-level surface (wl_subsurface_place_above(client, toplevel)),
 * whatever the windows' z-order or parent; the placements below compare
 * that with Windows.
 *
 * Child A is created first and presents red once. Space or a left click
 * creates child B with the same rectangle (a new child is at the top of
 * the z-order) and presents green and blue in turn every 50 ms until the
 * next Space or click, which destroys B. On Windows B covers A.
 *
 * Second argument, how B is placed:
 *   (none)  B is a sibling of A, as CreateWindow puts it (on Windows 10
 *           a later child is created below the earlier one, 2026-12-09);
 *   raise   B is a sibling of A, then SetWindowPos(B, HWND_TOP);
 *   nested  B is a child of A, covering A's client area.
 *   foreign B as with nested, but B and its swap chain belong to a second
 *           process (this program started with "helper"), as WebView2's
 *           window under AutoCAD's or Inventor's window does. Use Space,
 *           not a click, to add and remove B in this mode.
 *
 * "auto" as the first argument measures instead: B is created, presents
 * for 500 ms, then the pixel at the centre of the children is read from
 * the screen (GetDC(NULL), GetPixel) and the program prints which child is
 * visible. Meaningful where the screen can be read back (Windows, X11);
 * under winewayland look at the window instead.
 *
 * Original, AI-assisted (Claude), LGPL-2.1-or-later. The Vulkan setup
 * follows present-lag-vk.c (docs/wine-repro/winex11-vulkan-offscreen-present/).
 * vulkan-1.dll is loaded at run time.
 *
 * Usage: present-stack-vk.exe [auto|manual] [raise|nested|foreign]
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
    X(vkWaitForFences) X(vkResetFences) X(vkDeviceWaitIdle)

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
    VkSemaphore acquired, rendered;
    VkFence fence;
    unsigned int frames;
};

static struct chain a, b;
static HWND top;
static RECT child_rect;
static enum { PLACE_SIBLING, PLACE_RAISE, PLACE_NESTED, PLACE_FOREIGN } place;
static PROCESS_INFORMATION helper;
static BOOL helper_running;

static const float red[4] = {0.8f, 0.1f, 0.1f, 1.0f};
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
    app.pApplicationName = "present-stack-vk";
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
    swci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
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
    if ((vr = pvkCreateSemaphore(device, &semi, NULL, &c->rendered))) return fail("vkCreateSemaphore", vr);
    memset(&fci, 0, sizeof(fci));
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    if ((vr = pvkCreateFence(device, &fci, NULL, &c->fence))) return fail("vkCreateFence", vr);
    printf("swap chain on %p: %ux%u, %u images, FIFO\n", hwnd, swci.imageExtent.width,
           swci.imageExtent.height, c->image_count);
    fflush(stdout);
    return 0;
}

static void chain_destroy(struct chain *c)
{
    if (!device) return;
    pvkDeviceWaitIdle(device);
    if (c->fence) pvkDestroyFence(device, c->fence, NULL);
    if (c->rendered) pvkDestroySemaphore(device, c->rendered, NULL);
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

    if (!c->swapchain) return;
    pvkWaitForFences(device, 1, &c->fence, VK_TRUE, UINT64_MAX);
    pvkResetFences(device, 1, &c->fence);
    if ((vr = pvkAcquireNextImageKHR(device, c->swapchain, UINT64_MAX, c->acquired, VK_NULL_HANDLE, &index)) < 0)
    {
        printf("%p: vkAcquireNextImageKHR %d\n", c->hwnd, vr);
        fflush(stdout);
        return;
    }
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
    submit.pSignalSemaphores = &c->rendered;
    pvkQueueSubmit(queue, 1, &submit, c->fence);

    memset(&present, 0, sizeof(present));
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &c->rendered;
    present.swapchainCount = 1;
    present.pSwapchains = &c->swapchain;
    present.pImageIndices = &index;
    pvkQueuePresentKHR(queue, &present);
    c->frames++;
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

static HWND find_foreign_b(void)
{
    return FindWindowExA(a.hwnd, NULL, "present_stack_vk_helper", NULL);
}

static void foreign_start(void)
{
    char exe[MAX_PATH], cmd[MAX_PATH + 96];
    STARTUPINFOA si;

    if (helper_running) return;
    GetModuleFileNameA(NULL, exe, sizeof(exe));
    sprintf(cmd, "\"%s\" helper %llu %ld %ld", exe, (unsigned long long)(ULONG_PTR)a.hwnd,
            child_rect.right - child_rect.left, child_rect.bottom - child_rect.top);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    fflush(stdout);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &helper))
    {
        printf("FAIL CreateProcess helper %lu, command line %s\n", GetLastError(), cmd);
        fflush(stdout);
        return;
    }
    helper_running = TRUE;
    printf("helper process %lu started for child B under A %p\n", helper.dwProcessId, a.hwnd);
    fflush(stdout);
}

static void foreign_end(void)
{
    DWORD code = 0, start;
    HWND hwnd;

    if (!helper_running) return;
    if ((hwnd = find_foreign_b())) PostMessageA(hwnd, WM_CLOSE, 0, 0);
    else printf("child B of the helper not found\n");
    /* Keep pumping: destroying the helper's child sends WM_PARENTNOTIFY to A's thread. */
    start = GetTickCount();
    while (MsgWaitForMultipleObjects(1, &helper.hProcess, FALSE, 100, QS_ALLINPUT) != WAIT_OBJECT_0)
    {
        pump();
        if (GetTickCount() - start > 5000)
        {
            TerminateProcess(helper.hProcess, 99);
            break;
        }
    }
    GetExitCodeProcess(helper.hProcess, &code);
    CloseHandle(helper.hProcess);
    CloseHandle(helper.hThread);
    helper_running = FALSE;
    printf("helper process ended, exit code %lu\n", code);
    fflush(stdout);
    chain_present(&a, red);
}

static void b_start(void)
{
    HWND hwnd;

    if (place == PLACE_FOREIGN) { foreign_start(); return; }
    if (b.hwnd) return;
    if (place == PLACE_NESTED)
        hwnd = CreateWindowA("present_stack_vk_child", "B", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                             0, 0, child_rect.right - child_rect.left, child_rect.bottom - child_rect.top,
                             a.hwnd, NULL, GetModuleHandleA(NULL), NULL);
    else
        hwnd = CreateWindowA("present_stack_vk_child", "B", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                             child_rect.left, child_rect.top, child_rect.right - child_rect.left,
                             child_rect.bottom - child_rect.top, top, NULL, GetModuleHandleA(NULL), NULL);
    if (!hwnd || chain_create(&b, hwnd))
    {
        if (hwnd) DestroyWindow(hwnd);
        return;
    }
    if (place == PLACE_RAISE) SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (place == PLACE_NESTED)
        printf("child B %p created as a child of A %p\n", hwnd, a.hwnd);
    else
        printf("child B %p created as a sibling of A %p (%s); top of the z-order: %s\n", hwnd, a.hwnd,
               place == PLACE_RAISE ? "raised with HWND_TOP" : "as created",
               GetWindow(top, GW_CHILD) == hwnd ? "B" : "A");
    fflush(stdout);
    chain_present(&b, green);
    SetTimer(top, 1, 50, NULL);
}

static void b_end(void)
{
    HWND hwnd = b.hwnd;

    if (place == PLACE_FOREIGN) { foreign_end(); return; }
    if (!hwnd) return;
    KillTimer(top, 1);
    printf("child B destroyed after %u presents\n", b.frames);
    fflush(stdout);
    chain_destroy(&b);
    DestroyWindow(hwnd);
    chain_present(&a, red);
}

static LRESULT CALLBACK top_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg)
    {
    case WM_LBUTTONDOWN:
        if (b.hwnd || helper_running) b_end(); else b_start();
        return 0;
    case WM_TIMER:
        if (wparam == 1 && b.hwnd) chain_present(&b, (b.frames & 1) ? blue : green);
        return 0;
    case WM_KEYDOWN:
        if (wparam == VK_SPACE) { if (b.hwnd || helper_running) b_end(); else b_start(); }
        else if (wparam == VK_ESCAPE) DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK child_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_LBUTTONDOWN) return top_proc(top, msg, wparam, lparam);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK helper_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg)
    {
    case WM_TIMER:
        chain_present(&b, (b.frames & 1) ? blue : green);
        return 0;
    case WM_CLOSE:
        KillTimer(hwnd, 1);
        printf("helper: child B destroyed after %u presents\n", b.frames);
        fflush(stdout);
        chain_destroy(&b);
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* second process: child B under the first process's child A */
static int helper_main(int argc, char **argv)
{
    WNDCLASSA wc;
    HWND parent, hwnd;
    MSG msg;
    int w, h;

    if (argc < 5) return fail("helper arguments", argc);
    parent = (HWND)(ULONG_PTR)_strtoui64(argv[2], NULL, 10);
    w = atoi(argv[3]);
    h = atoi(argv[4]);
    SetProcessDPIAware();
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = helper_proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.lpszClassName = "present_stack_vk_helper";
    RegisterClassA(&wc);
    hwnd = CreateWindowA("present_stack_vk_helper", "B", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                         0, 0, w, h, parent, NULL, wc.hInstance, NULL);
    if (!hwnd) return fail("helper CreateWindow child of the other process's window", (int)GetLastError());
    if (init_instance() || chain_create(&b, hwnd)) return 1;
    printf("helper: child B %p created as a child of A %p (other process)\n", hwnd, parent);
    fflush(stdout);
    chain_present(&b, green);
    SetTimer(hwnd, 1, 50, NULL);
    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (device) pvkDestroyDevice(device, NULL);
    if (instance) pvkDestroyInstance(instance, NULL);
    return 0;
}

static const char *which(COLORREF c)
{
    int r = GetRValue(c), g = GetGValue(c), bl = GetBValue(c);
    if (r > 150 && g < 80 && bl < 80) return "A (red)";
    if (g > 120 && r < 80 && bl < 80) return "B (green)";
    if (bl > 150 && r < 80 && g < 120) return "B (blue)";
    return "neither";
}

static int measure(void)
{
    POINT centre = {(child_rect.left + child_rect.right) / 2, (child_rect.top + child_rect.bottom) / 2};
    DWORD start;
    COLORREF c;
    HDC screen;

    ClientToScreen(top, &centre);
    start = GetTickCount();
    while (GetTickCount() - start < 500) { pump(); Sleep(5); }
    screen = GetDC(NULL);
    c = GetPixel(screen, centre.x, centre.y);
    ReleaseDC(NULL, screen);
    printf("before B: screen at the centre shows %s\n", which(c));

    b_start();
    if (place == PLACE_FOREIGN)
    {
        if (!helper_running) return 1;
        start = GetTickCount();
        while (!find_foreign_b() && GetTickCount() - start < 5000) { pump(); Sleep(10); }
        if (!find_foreign_b()) printf("child B of the helper did not appear within 5 s\n");
    }
    else if (!b.hwnd) return 1;
    start = GetTickCount();
    while (GetTickCount() - start < 500) { pump(); Sleep(5); }
    screen = GetDC(NULL);
    c = GetPixel(screen, centre.x, centre.y);
    ReleaseDC(NULL, screen);
    printf("with B: screen at the centre shows %s (rgb %d,%d,%d)\n", which(c), GetRValue(c), GetGValue(c), GetBValue(c));
    fflush(stdout);
    b_end();
    return 0;
}

int main(int argc, char **argv)
{
    BOOL use_auto = argc > 1 && !strcmp(argv[1], "auto");
    WNDCLASSA wc;
    HWND child;
    MSG msg;
    int ret = 0;

    if (argc > 1 && !strcmp(argv[1], "helper")) return helper_main(argc, argv);
    if (argc > 2 && !strcmp(argv[2], "raise")) place = PLACE_RAISE;
    if (argc > 2 && !strcmp(argv[2], "foreign")) place = PLACE_FOREIGN;
    if (argc > 2 && !strcmp(argv[2], "nested")) place = PLACE_NESTED;
    SetProcessDPIAware();
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = top_proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = GetStockObject(GRAY_BRUSH);
    wc.lpszClassName = "present_stack_vk_top";
    RegisterClassA(&wc);
    wc.lpfnWndProc = child_proc;
    wc.hbrBackground = NULL;
    wc.lpszClassName = "present_stack_vk_child";
    RegisterClassA(&wc);

    top = CreateWindowA("present_stack_vk_top", "present-stack-vk", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                        100, 100, 640, 480, NULL, NULL, wc.hInstance, NULL);
    if (!top) return fail("CreateWindow top", (int)GetLastError());
    GetClientRect(top, &child_rect);
    InflateRect(&child_rect, -40, -40);
    child = CreateWindowA("present_stack_vk_child", "A", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                          child_rect.left, child_rect.top, child_rect.right - child_rect.left,
                          child_rect.bottom - child_rect.top, top, NULL, wc.hInstance, NULL);
    if (!child) return fail("CreateWindow child", (int)GetLastError());
    ShowWindow(top, SW_SHOW);
    UpdateWindow(top);

    if (init_instance() || chain_create(&a, child)) return 1;
    chain_present(&a, red);
    printf("child A %p is red; Space or a left click: child B (green/blue) over it, again: remove B; Esc: quit\n",
           child);
    fflush(stdout);

    if (use_auto)
    {
        ret = measure();
        chain_destroy(&a);
        if (device) pvkDestroyDevice(device, NULL);
        if (instance) pvkDestroyInstance(instance, NULL);
        DestroyWindow(top);
        pump();
        return ret;
    }
    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (helper_running) foreign_end();
    chain_destroy(&b);
    chain_destroy(&a);
    if (device) pvkDestroyDevice(device, NULL);
    if (instance) pvkDestroyInstance(instance, NULL);
    return ret;
}
