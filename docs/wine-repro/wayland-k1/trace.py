"""Count fixed K1 trace markers. No log text or identifiers are printed."""
import re
import sys
from pathlib import Path

patterns = {
    "helper_load": rb":loaddll:.*loaded.*order-helper\.exe",
    "fb_init": rb"Initialized framebuffer ",
    "fb_error": rb"glCheckFramebufferStatus returned ",
    "fb_empty": rb"created color buffer [^,\n]+, \((?:0,\s*\d+|\d+,\s*0)\)",
    "fb_child": rb"created color buffer [^,\n]+, \(240,\s*160\)",
    "mesa_invalid_op": rb"Mesa: User error: GL_INVALID_OPERATION\b",
    "mesa_invalid_fb": rb"Mesa: User error: GL_INVALID_FRAMEBUFFER_OPERATION\b",
    "try_remote": rb":d3dkmt:d3dkmt_swapchain_create_remote\b",
    "host_create": rb":wgl:create_opengl_swapchain\s+toplevel ",
    "created": rb"created external swapchain",
    "failed_create": rb"failed to create external swapchain",
    "acquire_failed": rb"failed to acquire swapchain image",
    "queued": rb":d3dkmt:d3dkmt_swapchain_queue_present\b",
    "release": rb":d3dkmt:d3dkmt_swapchain_release_image\b",
    "surface_create": rb":win:client_surface_create\s+created ",
    "sub_placement": rb"wl_subsurface[@#][0-9]+\.place_above\(",
    "protocol_error": rb"wl_display[@#][0-9]+\.error\(",
}
markers = re.compile(b"|".join(b"(?P<" + key.encode() + b">" + value + b")"
                               for key, value in patterns.items()), re.I)


def counts(lines):
    result = dict.fromkeys(patterns, 0)
    for line in lines:
        for match in markers.finditer(line):
            result[match.lastgroup] += 1
    return result


if __name__ == "__main__":
    for arch in ("x86_64", "i686"):
        with (Path(sys.argv[1]) / (arch + ".log")).open("rb") as stream:
            print(arch, *(f"{k}={v}" for k, v in counts(stream).items()))
