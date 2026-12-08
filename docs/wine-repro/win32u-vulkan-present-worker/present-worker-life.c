#include <windows.h>
#include <stdio.h>
#define VK_USE_PLATFORM_WIN32_KHR
#include "vulkan.h"
#define F(n) static PFN_##n p##n;
#define LOADI(n) p##n = (PFN_##n)GetProcAddress(vk, #n)
F(vkCreateInstance) F(vkEnumeratePhysicalDevices) F(vkCreateDevice) F(vkDestroyDevice) F(vkCreateWin32SurfaceKHR)
F(vkCreateSwapchainKHR) F(vkDestroySwapchainKHR) F(vkGetSwapchainImagesKHR) F(vkAcquireNextImageKHR) F(vkQueuePresentKHR)
F(vkGetDeviceQueue) F(vkCreateFence) F(vkWaitForFences) F(vkResetFences) F(vkDestroyFence) F(vkDestroySurfaceKHR)
F(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) F(vkDeviceWaitIdle)
static HMODULE vk;
static CRITICAL_SECTION qcs;
static VkInstance inst; static VkPhysicalDevice pd; static HWND parent, child;

static VkDevice make_device(void)
{
    const char *ext[] = {"VK_KHR_swapchain"}; float prio = 1; VkDevice d;
    VkDeviceQueueCreateInfo q = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, NULL, 0, 0, 1, &prio};
    VkDeviceCreateInfo ci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, NULL, 0, 1, &q, 0, NULL, 1, ext};
    VkResult r = pvkCreateDevice(pd, &ci, NULL, &d); printf("create device %d\n", r); fflush(stdout); return d;
}

static void present_some(VkDevice d, int n, BOOL destroy_now)
{
    VkWin32SurfaceCreateInfoKHR si = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR, NULL, 0, GetModuleHandleA(0), child};
    VkSurfaceKHR s; VkSwapchainKHR sc; VkSurfaceCapabilitiesKHR caps; VkQueue q; VkFence f; uint32_t cnt = 0, idx, i;
    VkFenceCreateInfo fi = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    pvkCreateWin32SurfaceKHR(inst, &si, NULL, &s);
    pvkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, s, &caps);
    VkSwapchainCreateInfoKHR sci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, NULL, 0, s, caps.minImageCount, VK_FORMAT_B8G8R8A8_UNORM,
        VK_COLOR_SPACE_SRGB_NONLINEAR_KHR, caps.currentExtent, 1, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_SHARING_MODE_EXCLUSIVE, 0, NULL,
        VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR, VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_PRESENT_MODE_FIFO_KHR, VK_TRUE, VK_NULL_HANDLE};
    { VkResult r = pvkCreateSwapchainKHR(d, &sci, NULL, &sc); if (n > 8 || r) printf("swapchain %d\n", r); }
    pvkGetDeviceQueue(d, 0, 0, &q); pvkCreateFence(d, &fi, NULL, &f);
    for (i = 0; i < n; i++)
    {
        VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, NULL, 0, NULL, 1, &sc, &idx, NULL};
        pvkAcquireNextImageKHR(d, sc, 1000000000, VK_NULL_HANDLE, f, &idx);
        pvkWaitForFences(d, 1, &f, 0, 1000000000); pvkResetFences(d, 1, &f);
        EnterCriticalSection(&qcs);
        VkResult r = pvkQueuePresentKHR(q, &pi);
        LeaveCriticalSection(&qcs);
        if (n > 8 && (i == 0 || i == n - 1)) { printf("present %u: %d\n", i, r); fflush(stdout); }
        if (n <= 8) Sleep(i % 3);
    }
    if (!destroy_now) { Sleep(200); pvkDeviceWaitIdle(d); }
    pvkDestroySwapchainKHR(d, sc, NULL); pvkDestroyFence(d, f, NULL); pvkDestroySurfaceKHR(inst, s, NULL);
    if (n > 8) { printf("swapchain destroyed\n"); fflush(stdout); }
}

static volatile LONG stop_bg;
static VkDevice bg_device; static HWND bg_child; static VkSwapchainKHR bg_swapchain;
static DWORD WINAPI background(void *arg)
{
    VkWin32SurfaceCreateInfoKHR si = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR, NULL, 0, GetModuleHandleA(0), bg_child};
    VkSurfaceKHR s; VkSwapchainKHR sc; VkSurfaceCapabilitiesKHR caps; VkQueue q; VkFence f; uint32_t idx; unsigned int n = 0;
    VkFenceCreateInfo fi = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkDevice d = bg_device;
    pvkCreateWin32SurfaceKHR(inst, &si, NULL, &s);
    pvkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, s, &caps);
    VkSwapchainCreateInfoKHR sci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, NULL, 0, s, caps.minImageCount, VK_FORMAT_B8G8R8A8_UNORM,
        VK_COLOR_SPACE_SRGB_NONLINEAR_KHR, caps.currentExtent, 1, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_SHARING_MODE_EXCLUSIVE, 0, NULL,
        VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR, VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_PRESENT_MODE_FIFO_KHR, VK_TRUE, VK_NULL_HANDLE};
    pvkCreateSwapchainKHR(d, &sci, NULL, &sc);
    bg_swapchain = sc;
    pvkGetDeviceQueue(d, 0, 0, &q); pvkCreateFence(d, &fi, NULL, &f);
    while (!stop_bg)
    {
        VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, NULL, 0, NULL, 1, &sc, &idx, NULL};
        pvkAcquireNextImageKHR(d, sc, 1000000000, VK_NULL_HANDLE, f, &idx);
        pvkWaitForFences(d, 1, &f, 0, 1000000000); pvkResetFences(d, 1, &f);
        EnterCriticalSection(&qcs); pvkQueuePresentKHR(q, &pi); LeaveCriticalSection(&qcs);
        n++; Sleep(1);
    }
    pvkDeviceWaitIdle(d);
    pvkDestroySwapchainKHR(d, sc, NULL); pvkDestroyFence(d, f, NULL); pvkDestroySurfaceKHR(inst, s, NULL);
    printf("background presents %u\n", n);
    return 0;
}

static DWORD WINAPI other(void *arg) { Sleep(300); printf("other thread exits\n"); fflush(stdout); return 0; }

int main(int argc, char **argv)
{
    const char *iext[] = {"VK_KHR_surface", "VK_KHR_win32_surface"}; uint32_t n = 1; VkDevice d; int k;
    VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, NULL, 0, NULL, 0, NULL, 2, iext};
    InitializeCriticalSection(&qcs);
    vk = LoadLibraryA("vulkan-1.dll");
    LOADI(vkCreateInstance); LOADI(vkEnumeratePhysicalDevices); LOADI(vkCreateDevice); LOADI(vkDestroyDevice); LOADI(vkCreateWin32SurfaceKHR);
    LOADI(vkCreateSwapchainKHR); LOADI(vkDestroySwapchainKHR); LOADI(vkGetSwapchainImagesKHR); LOADI(vkAcquireNextImageKHR); LOADI(vkQueuePresentKHR);
    LOADI(vkGetDeviceQueue); LOADI(vkCreateFence); LOADI(vkWaitForFences); LOADI(vkResetFences); LOADI(vkDestroyFence); LOADI(vkDestroySurfaceKHR);
    LOADI(vkGetPhysicalDeviceSurfaceCapabilitiesKHR); LOADI(vkDeviceWaitIdle);
    printf("instance %d\n", pvkCreateInstance(&ici, NULL, &inst));
    pvkEnumeratePhysicalDevices(inst, &n, &pd);
    parent = CreateWindowA("static", "p", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN, 50, 50, 400, 300, 0, 0, 0, 0);
    child = CreateWindowA("static", "", WS_CHILD | WS_VISIBLE, 20, 20, 300, 200, parent, 0, 0, 0);
    if (argc > 1 && !strcmp(argv[1], "exit"))
    {
        HMODULE dl = LoadLibraryA("detach.dll");
        void (*set_objects)(VkDevice, VkSwapchainKHR) = (void *)GetProcAddress(dl, "set_objects");
        HWND child2 = CreateWindowA("static", "", WS_CHILD | WS_VISIBLE, 200, 150, 150, 100, parent, 0, 0, 0);
        d = make_device();
        bg_device = d; bg_child = child2;
        CloseHandle(CreateThread(NULL, 0, background, NULL, 0, NULL));
        Sleep(atoi(argv[2]));
        set_objects(d, bg_swapchain);
        { void (*set_window)(HWND) = (void *)GetProcAddress(dl, "set_window"); if (set_window) set_window(child2); }
        printf("ExitProcess(7)\n"); fflush(stdout);
        ExitProcess(7);
    }
    if (argc > 1)
    {
        HWND child2 = CreateWindowA("static", "", WS_CHILD | WS_VISIBLE, 200, 150, 150, 100, parent, 0, 0, 0);
        HANDLE bg;
        d = make_device();
        bg_device = d; bg_child = child2;
        bg = CreateThread(NULL, 0, background, NULL, 0, NULL);
        for (k = 0; k < atoi(argv[1]); k++)
            present_some(d, 3 + k % 5, TRUE);
        stop_bg = 1; WaitForSingleObject(bg, INFINITE);
        pvkDestroyDevice(d, NULL);
        printf("stress done\n");
        return 0;
    }
    for (k = 0; k < 2; k++)
    {
        d = make_device();
        present_some(d, 30, k == 1);
        pvkDestroyDevice(d, NULL);
        printf("device destroyed\n"); fflush(stdout);
        Sleep(300);
    }
    d = make_device();
    present_some(d, 10, FALSE);
    if (!getenv("NO_OTHER")) CloseHandle(CreateThread(NULL, 0, other, NULL, 0, NULL));
    printf("main thread exits with the device alive\n"); fflush(stdout);
    ExitThread(42);
}
