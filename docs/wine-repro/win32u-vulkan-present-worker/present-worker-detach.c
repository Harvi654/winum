#include <windows.h>
#include <stdio.h>
#include "vulkan.h"
static VkDevice dev; static VkSwapchainKHR sc; static HWND win;
__declspec(dllexport) void set_window(HWND w) { win = w; }
__declspec(dllexport) void set_objects(VkDevice d, VkSwapchainKHR s) { dev = d; sc = s; }
BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, void *reserved)
{
    if (reason == DLL_PROCESS_DETACH && dev)
    {
        HMODULE vk = GetModuleHandleA("vulkan-1.dll");
        PFN_vkDestroySwapchainKHR ds = (void *)GetProcAddress(vk, "vkDestroySwapchainKHR");
        PFN_vkDestroyDevice dd = (void *)GetProcAddress(vk, "vkDestroyDevice");
        DWORD t = GetTickCount();
        ds(dev, sc, NULL);
        dd(dev, NULL);
        if (win) { BOOL r = DestroyWindow(win); printf("DestroyWindow %d\n", r); }
        printf("detach cleanup done in %lu ms\n", GetTickCount() - t); fflush(stdout);
    }
    return TRUE;
}
