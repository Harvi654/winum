"""Count fixed K1 trace markers. No log text or identifiers are printed."""
from collections import Counter
import re
import sys
from pathlib import Path

patterns = {
    "helper_load": rb":loaddll:.*loaded.*order-helper\.exe",
    "fb_init": rb"Initialized framebuffer ",
    "unsupported_color": rb":wgl:color_format_from_pfd\s+Unsupported format type ",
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


# Print only numeric GL fields from Wine's own framebuffer diagnostics.
fields = {
    "rgba": rb":wgl:color_format_from_pfd\s+format type \d+ bits (\d+/\d+/\d+/\d+)\b",
    "stencil_depth": rb":wgl:depth_format_from_pfd\s+format bits (\d+/\d+)\b",
    "fb_status": rb"glCheckFramebufferStatus returned (0x[0-9a-f]{1,8})\b",
    "slot": rb":wgl:create_framebuffer\s+drawable \S+ created color buffer (0x[0-9a-f]+?)/\d+, \(",
}
details = {key: re.compile(value, re.I) for key, value in fields.items()}


def counts(lines):
    result = dict.fromkeys(patterns, 0)
    samples = Counter()
    for line in lines:
        if b":wgl:" in line:
            for key, pattern in details.items():
                for value in pattern.findall(line):
                    samples[f"{key}[{value.decode('ascii')}]_count"] += 1
        for match in markers.finditer(line):
            result[match.lastgroup] += 1
    result.update(samples)
    return result


if __name__ == "__main__":
    for arch in ("x86_64", "i686"):
        with (Path(sys.argv[1]) / (arch + ".log")).open("rb") as stream:
            print(arch, *(f"{k}={v}" for k, v in counts(stream).items()))
