"""Check the internal notification boundary in a patched Wine tree."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import sys

source = (Path(sys.argv[1]) / 'dlls/win32u/vulkan.c').read_text()
create = source.split('static VkResult win32u_vkCreateSwapchainKHR(', 1)[1].split('\n}', 1)[0]
present = source.split('static VkResult win32u_vkQueuePresentKHR(', 1)[1].split('\n}', 1)[0]
assert '->set_swapchain_extent' not in create, 'an unused chain must not restrict the viewport'
assert 'swapchain->host_extent = create_info_host.imageExtent;' in create
notify = present.index('->set_swapchain_extent(')
update = present.index('client_surface_update(')
assert notify < update < present.index('device->p_vkQueuePresentKHR(')
assert 'swapchain->host_extent.width' in present[notify:update]
assert 'swapchain->host_extent.height' in present[notify:update]
