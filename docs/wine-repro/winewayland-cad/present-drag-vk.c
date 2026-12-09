/*
 * present-drag-vk: present-lag-vk (docs/wine-repro/winex11-vulkan-offscreen-present/)
 * with a drag mode: while the left mouse button is held over the window, the
 * colour changes every 50 ms from a timer, as a CAD program redraws during an
 * orbit. Shows whether a window's Vulkan frames reach the screen while a
 * button is held (AutoCAD's orbit under winewayland shows no frames until the
 * buttons are released).
 *
 * Derived from present-lag-vk.c (this repository):
 *
 * Original, AI-assisted (Claude), LGPL-2.1-or-later.
 *
 * A Vulkan swap chain (FIFO, cleared with vkCmdClearColorImage) on a child
 * window (default, "child") or on the top-level window ("top"). Each turn
 * of the mouse wheel or press of Space clears to the next colour of red,
 * green, blue and presents once; nothing else on the window changes.
 * "auto" as the second argument measures instead: 30 presents, 250 ms
 * apart, and after each one the pixel at the centre of the swap chain
 * window is read from the screen (GetDC(NULL), GetPixel) every millisecond
 * for up to a second, without dispatching anything to the window first.
 * It prints the colour right after vkQueuePresentKHR() returned and the
 * time until the screen showed the new colour.
 *
 * vulkan-1.dll is loaded at run time, so the program builds without the
 * Vulkan loader library and reports "no vulkan-1.dll" where there is none.
 *
 * "layered" as an extra argument adds what AutoCAD shows during an orbit
 * (2026-12-09 trace, README "Issue 6"): a layered strip owned by the
 * top-level window over the lower edge of the swap chain window, like
 * AutoCAD's command line, and, while the left button is held, a second
 * layered popup owned by the strip (WS_EX_LAYERED | WS_EX_TOOLWINDOW |
 * WS_EX_NOACTIVATE) over the swap chain window, redrawn with
 * UpdateLayeredWindow() every 16 ms and destroyed when the button is
 * released. Both are half-transparent grey with an opaque border.
 *
 * Usage: present-drag-vk.exe [child|top] [auto] [layered]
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

static VkInstance instance;
static VkPhysicalDevice physical_device;
static VkDevice device;
static VkQueue queue;
static VkSurfaceKHR surface;
static VkSwapchainKHR swapchain;
static VkImage images[8];
static uint32_t image_count;
static VkCommandPool pool;
static VkCommandBuffer cmd;
static VkSemaphore acquired, rendered;
static VkFence fence;
static HWND target;
static HWND top_window, bar, popup;
static BOOL use_layered;
static unsigned int frame, popup_updates;

static const float colours[3][4] =
{
    {0.8f, 0.1f, 0.1f, 1.0f}, /* red */
    {0.1f, 0.7f, 0.1f, 1.0f}, /* green */
    {0.1f, 0.2f, 0.9f, 1.0f}, /* blue */
};
static const char *names[3] = {"red", "green", "blue"};

static COLORREF expected_colour(unsigned int n)
{
    const float *c = colours[n % 3];
    return RGB((int)(c[0] * 255.0f + 0.5f), (int)(c[1] * 255.0f + 0.5f), (int)(c[2] * 255.0f + 0.5f));
}

static BOOL colour_close(COLORREF a, COLORREF b)
{
    return abs(GetRValue(a) - GetRValue(b)) <= 8 && abs(GetGValue(a) - GetGValue(b)) <= 8
            && abs(GetBValue(a) - GetBValue(b)) <= 8;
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

static void barrier(VkImage image, VkImageLayout from, VkImageLayout to, VkAccessFlags src, VkAccessFlags dst)
{
    VkImageMemoryBarrier b;

    memset(&b, 0, sizeof(b));
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    b.srcAccessMask = src;
    b.dstAccessMask = dst;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange.levelCount = 1;
    b.subresourceRange.layerCount = 1;
    pvkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
                          VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                          0, 0, NULL, 0, NULL, 1, &b);
}

static void present_next(const char *why)
{
    VkCommandBufferBeginInfo begin;
    VkImageSubresourceRange range;
    VkClearColorValue clear;
    VkPipelineStageFlags stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSubmitInfo submit;
    VkPresentInfoKHR present;
    LARGE_INTEGER t, f;
    uint32_t index;
    VkResult vr;

    pvkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);
    pvkResetFences(device, 1, &fence);
    vr = pvkAcquireNextImageKHR(device, swapchain, UINT64_MAX, acquired, VK_NULL_HANDLE, &index);
    if (vr < 0)
    {
        printf("frame %u: vkAcquireNextImageKHR %d\n", frame, vr);
        fflush(stdout);
        frame++;
        return;
    }

    memset(&begin, 0, sizeof(begin));
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    pvkResetCommandBuffer(cmd, 0);
    pvkBeginCommandBuffer(cmd, &begin);
    barrier(images[index], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            0, VK_ACCESS_TRANSFER_WRITE_BIT);
    memcpy(clear.float32, colours[frame % 3], sizeof(clear.float32));
    memset(&range, 0, sizeof(range));
    range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    range.levelCount = 1;
    range.layerCount = 1;
    pvkCmdClearColorImage(cmd, images[index], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1, &range);
    barrier(images[index], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            VK_ACCESS_TRANSFER_WRITE_BIT, 0);
    pvkEndCommandBuffer(cmd);

    memset(&submit, 0, sizeof(submit));
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &acquired;
    submit.pWaitDstStageMask = &stage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &rendered;
    pvkQueueSubmit(queue, 1, &submit, fence);

    memset(&present, 0, sizeof(present));
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &rendered;
    present.swapchainCount = 1;
    present.pSwapchains = &swapchain;
    present.pImageIndices = &index;
    vr = pvkQueuePresentKHR(queue, &present);

    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    printf("frame %u %s (%s) presented image %u vr %d t %.3f s\n", frame, names[frame % 3], why,
           index, vr, (double)t.QuadPart / (double)f.QuadPart);
    fflush(stdout);
    frame++;
}

static int measure(void)
{
    unsigned int i, ms, seen = 0, late = 0, never = 0;
    COLORREF want, before, now = 0;
    LARGE_INTEGER f, t0, t1;
    POINT centre;
    RECT rc;
    HDC screen;

    GetClientRect(target, &rc);
    centre.x = rc.right / 2;
    centre.y = rc.bottom / 2;
    ClientToScreen(target, &centre);
    QueryPerformanceFrequency(&f);
    screen = GetDC(NULL);
    for (ms = 0; ms < 500; ms += 10) { pump(); Sleep(10); }
    printf("start pixel %06lx (expected %06lx)\n", (unsigned long)GetPixel(screen, centre.x, centre.y),
           (unsigned long)expected_colour(frame - 1));
    for (i = 0; i < 30; i++)
    {
        want = expected_colour(frame);
        present_next("auto");
        QueryPerformanceCounter(&t0);
        before = GetPixel(screen, centre.x, centre.y);
        for (;;)
        {
            now = GetPixel(screen, centre.x, centre.y);
            QueryPerformanceCounter(&t1);
            if (colour_close(now, want)) break;
            if ((t1.QuadPart - t0.QuadPart) * 1000 > f.QuadPart * 1000) break;
            Sleep(1);
        }
        if (colour_close(now, want))
        {
            double lat = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart;
            printf("  pixel right after present %06lx (%s), new colour after %.1f ms\n", (unsigned long)before,
                   colour_close(before, want) ? "new" : "old", lat);
            seen++;
            if (lat > 100.0) late++;
        }
        else
        {
            printf("  pixel right after present %06lx, still %06lx after 1000 ms (expected %06lx)\n",
                   (unsigned long)before, (unsigned long)now, (unsigned long)want);
            never++;
        }
        for (ms = 0; ms < 250; ms += 10) { pump(); Sleep(10); }
    }
    ReleaseDC(NULL, screen);
    printf("summary: %u presents, %u reached the screen within 1000 ms (%u after more than 100 ms), %u did not\n",
           i, seen, late, never);
    return never ? 2 : 0;
}

/* Fills a w x h premultiplied ARGB image: half-transparent grey, an opaque
 * border, and an opaque bar whose position moves with n, and puts it on
 * the layered window with UpdateLayeredWindow(). */
static void update_layered(HWND hwnd, int x, int y, int w, int h, unsigned int n)
{
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    POINT dst = {x, y}, src = {0, 0};
    SIZE size = {w, h};
    BITMAPINFO bmi;
    HDC screen, mem;
    HBITMAP bmp, old;
    DWORD *bits;
    int i, j, mark = (int)(n * 7 % (unsigned int)w);

    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    screen = GetDC(NULL);
    mem = CreateCompatibleDC(screen);
    bmp = CreateDIBSection(screen, &bmi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    if (!bmp)
    {
        DeleteDC(mem);
        ReleaseDC(NULL, screen);
        return;
    }
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
        {
            BOOL edge = !i || !j || i == w - 1 || j == h - 1 || (i >= mark && i < mark + 4);
            bits[j * w + i] = edge ? 0xff202020 : 0x80404040; /* premultiplied */
        }
    old = SelectObject(mem, bmp);
    if (!UpdateLayeredWindow(hwnd, screen, &dst, &size, mem, &src, 0, &blend, ULW_ALPHA))
        printf("UpdateLayeredWindow failed, error %lu\n", GetLastError());
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(NULL, screen);
}

static void target_screen_rect(RECT *rc)
{
    GetClientRect(target, rc);
    MapWindowPoints(target, NULL, (POINT *)rc, 2);
}

static void bar_create(void)
{
    RECT rc;

    target_screen_rect(&rc);
    bar = CreateWindowExA(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, "present_drag_vk_layered",
                          NULL, WS_POPUP, rc.left + 20, rc.bottom - 28, rc.right - rc.left - 40, 28,
                          top_window, NULL, GetModuleHandleA(NULL), NULL);
    if (!bar) return;
    update_layered(bar, rc.left + 20, rc.bottom - 28, rc.right - rc.left - 40, 28, 0);
    ShowWindow(bar, SW_SHOWNOACTIVATE);
}

static void popup_update(void)
{
    RECT rc;

    target_screen_rect(&rc);
    update_layered(popup, rc.left + 20, rc.bottom - 28 - 48, 366, 48, ++popup_updates);
}

static void popup_start(void)
{
    if (!use_layered || popup) return;
    popup = CreateWindowExA(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, "present_drag_vk_layered",
                            NULL, WS_POPUP, 0, 0, 1, 1, bar ? bar : top_window, NULL,
                            GetModuleHandleA(NULL), NULL);
    if (!popup) return;
    popup_update();
    ShowWindow(popup, SW_SHOWNOACTIVATE);
    SetTimer(top_window, 2, 16, NULL);
}

static void popup_end(void)
{
    if (!popup) return;
    KillTimer(top_window, 2);
    DestroyWindow(popup);
    popup = NULL;
    printf("layered popup: %u UpdateLayeredWindow calls\n", popup_updates);
    fflush(stdout);
    popup_updates = 0;
}

static LRESULT CALLBACK top_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg)
    {
    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        SetTimer(top_window, 1, 50, NULL);
        popup_start();
        present_next("drag start");
        return 0;
    case WM_TIMER:
        if (wparam == 1) present_next("drag");
        else if (wparam == 2 && popup) popup_update();
        return 0;
    case WM_LBUTTONUP:
        KillTimer(top_window, 1);
        popup_end();
        ReleaseCapture();
        present_next("drag end");
        return 0;
    case WM_MOUSEWHEEL:
        present_next("wheel");
        return 0;
    case WM_KEYDOWN:
        if (wparam == VK_SPACE) present_next("space");
        else if (wparam == VK_ESCAPE) DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK layered_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK child_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    /* clicks over the child window drive the same drag as over the top-level */
    if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP || msg == WM_TIMER)
        return top_proc(hwnd, msg, wparam, lparam);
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

static int fail(const char *what, int code)
{
    printf("FAIL %s %d\n", what, code);
    return 1;
}

static int init_vulkan(HINSTANCE hinst)
{
    static const char *instance_exts[] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
    static const char *device_exts[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    PFN_vkGetInstanceProcAddr get_proc;
    VkApplicationInfo app;
    VkInstanceCreateInfo ici;
    VkWin32SurfaceCreateInfoKHR sci;
    VkPhysicalDevice devices[8];
    VkPhysicalDeviceProperties props;
    VkQueueFamilyProperties families[16];
    VkDeviceQueueCreateInfo qci;
    VkDeviceCreateInfo dci;
    VkSurfaceCapabilitiesKHR caps;
    VkSurfaceFormatKHR formats[64];
    VkSwapchainCreateInfoKHR swci;
    VkCommandPoolCreateInfo pci;
    VkCommandBufferAllocateInfo cbai;
    VkSemaphoreCreateInfo semi;
    VkFenceCreateInfo fci;
    uint32_t count, family = UINT32_MAX, fcount, i, j;
    float priority = 1.0f;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkResult vr;
    HMODULE vulkan;

    if (!(vulkan = LoadLibraryA("vulkan-1.dll"))) return fail("no vulkan-1.dll", (int)GetLastError());
    get_proc = (PFN_vkGetInstanceProcAddr)(void *)GetProcAddress(vulkan, "vkGetInstanceProcAddr");
    if (!get_proc) return fail("no vkGetInstanceProcAddr", 0);
    pvkCreateInstance = (PFN_vkCreateInstance)get_proc(NULL, "vkCreateInstance");

    memset(&app, 0, sizeof(app));
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "present-lag-vk";
    app.apiVersion = VK_API_VERSION_1_1;
    memset(&ici, 0, sizeof(ici));
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = 2;
    ici.ppEnabledExtensionNames = instance_exts;
    if ((vr = pvkCreateInstance(&ici, NULL, &instance))) return fail("vkCreateInstance", vr);
#define X(name) if (!(p##name = (PFN_##name)get_proc(instance, #name))) return fail("no " #name, 0);
    VK_FUNCS
#undef X

    memset(&sci, 0, sizeof(sci));
    sci.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    sci.hinstance = hinst;
    sci.hwnd = target;
    if ((vr = pvkCreateWin32SurfaceKHR(instance, &sci, NULL, &surface))) return fail("vkCreateWin32SurfaceKHR", vr);

    count = ARRAYSIZE(devices);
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
    dci.ppEnabledExtensionNames = device_exts;
    if ((vr = pvkCreateDevice(physical_device, &dci, NULL, &device))) return fail("vkCreateDevice", vr);
    pvkGetDeviceQueue(device, family, 0, &queue);

    if ((vr = pvkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &caps)))
        return fail("vkGetPhysicalDeviceSurfaceCapabilitiesKHR", vr);
    count = ARRAYSIZE(formats);
    if ((vr = pvkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &count, formats)) < 0 || !count)
        return fail("vkGetPhysicalDeviceSurfaceFormatsKHR", vr);
    for (i = 0; i < count; i++)
        if (formats[i].format == VK_FORMAT_B8G8R8A8_UNORM) format = formats[i].format;
    if (format == VK_FORMAT_UNDEFINED) return fail("no VK_FORMAT_B8G8R8A8_UNORM", (int)count);
    if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT))
        return fail("swap chain images cannot be transfer destinations", (int)caps.supportedUsageFlags);

    memset(&swci, 0, sizeof(swci));
    swci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swci.surface = surface;
    swci.minImageCount = caps.minImageCount < 2 ? 2 : caps.minImageCount;
    if (caps.maxImageCount && swci.minImageCount > caps.maxImageCount) swci.minImageCount = caps.maxImageCount;
    swci.imageFormat = format;
    swci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    swci.imageExtent = caps.currentExtent;
    if (swci.imageExtent.width == UINT32_MAX)
    {
        RECT rc;
        GetClientRect(target, &rc);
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
    if ((vr = pvkCreateSwapchainKHR(device, &swci, NULL, &swapchain))) return fail("vkCreateSwapchainKHR", vr);
    image_count = ARRAYSIZE(images);
    if ((vr = pvkGetSwapchainImagesKHR(device, swapchain, &image_count, images)) < 0)
        return fail("vkGetSwapchainImagesKHR", vr);
    printf("swap chain %ux%u, %u images, FIFO\n", swci.imageExtent.width, swci.imageExtent.height, image_count);

    memset(&pci, 0, sizeof(pci));
    pci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = family;
    if ((vr = pvkCreateCommandPool(device, &pci, NULL, &pool))) return fail("vkCreateCommandPool", vr);
    memset(&cbai, 0, sizeof(cbai));
    cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool = pool;
    cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = 1;
    if ((vr = pvkAllocateCommandBuffers(device, &cbai, &cmd))) return fail("vkAllocateCommandBuffers", vr);
    memset(&semi, 0, sizeof(semi));
    semi.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    if ((vr = pvkCreateSemaphore(device, &semi, NULL, &acquired))) return fail("vkCreateSemaphore", vr);
    if ((vr = pvkCreateSemaphore(device, &semi, NULL, &rendered))) return fail("vkCreateSemaphore", vr);
    memset(&fci, 0, sizeof(fci));
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    if ((vr = pvkCreateFence(device, &fci, NULL, &fence))) return fail("vkCreateFence", vr);
    return 0;
}

static void cleanup(void)
{
    if (device)
    {
        pvkDeviceWaitIdle(device);
        if (fence) pvkDestroyFence(device, fence, NULL);
        if (rendered) pvkDestroySemaphore(device, rendered, NULL);
        if (acquired) pvkDestroySemaphore(device, acquired, NULL);
        if (pool) pvkDestroyCommandPool(device, pool, NULL);
        if (swapchain) pvkDestroySwapchainKHR(device, swapchain, NULL);
        pvkDestroyDevice(device, NULL);
    }
    if (surface) pvkDestroySurfaceKHR(instance, surface, NULL);
    if (instance) pvkDestroyInstance(instance, NULL);
}

int main(int argc, char **argv)
{
    BOOL use_child = !(argc > 1 && !strcmp(argv[1], "top"));
    BOOL use_auto = FALSE;
    int i;
    WNDCLASSA wc;
    HWND top;
    RECT rc;
    MSG msg;
    int ret = 0;

    for (i = 2; i < argc; i++)
    {
        if (!strcmp(argv[i], "auto")) use_auto = TRUE;
        else if (!strcmp(argv[i], "layered")) use_layered = TRUE;
    }
    SetProcessDPIAware();
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = top_proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = GetStockObject(GRAY_BRUSH);
    wc.lpszClassName = "present_lag_vk_top";
    RegisterClassA(&wc);
    wc.lpfnWndProc = child_proc;
    wc.hbrBackground = NULL;
    wc.lpszClassName = "present_lag_vk_child";
    RegisterClassA(&wc);
    wc.lpfnWndProc = layered_proc;
    wc.lpszClassName = "present_drag_vk_layered";
    RegisterClassA(&wc);

    top = CreateWindowA("present_lag_vk_top", use_child ? "present-lag-vk child" : "present-lag-vk top",
                        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 100, 100, 640, 480,
                        NULL, NULL, wc.hInstance, NULL);
    if (!top) return fail("CreateWindow top", (int)GetLastError());
    top_window = top;
    target = top;
    if (use_child)
    {
        GetClientRect(top, &rc);
        target = CreateWindowA("present_lag_vk_child", NULL, WS_CHILD | WS_VISIBLE,
                               40, 40, rc.right - 80, rc.bottom - 80, top, NULL, wc.hInstance, NULL);
        if (!target) return fail("CreateWindow child", (int)GetLastError());
    }
    ShowWindow(top, SW_SHOW);
    UpdateWindow(top);
    if (use_layered) bar_create();

    if (init_vulkan(wc.hInstance))
    {
        cleanup();
        return 1;
    }
    printf("%s", use_layered ? "layered strip and popup on; " : "");
    printf("mode %s, swap chain on %s window; wheel or Space: next colour, hold the left button: a new colour every 50 ms, Esc: quit\n",
           use_child ? "child" : "top", use_child ? "a child" : "the top-level");
    fflush(stdout);
    present_next("start");

    if (use_auto)
    {
        ret = measure();
        cleanup();
        DestroyWindow(top);
        pump();
        return ret;
    }

    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    cleanup();
    return ret;
}
