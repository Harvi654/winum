"""Shared helpers of the Inventor end-to-end scripts (env from env.sh)."""
import json, os, subprocess
from PIL import Image

HC = os.environ['HC']
GRIM = os.environ['GRIM']
SCALE = float(os.environ['INV_SCALE'])
HOME = (0x45, 0x4f, 0x61)  # background of Inventor's Home page


def clients():
    return json.loads(subprocess.run([HC, 'hyprctl', 'clients', '-j'], capture_output=True, text=True).stdout)


def inventor():
    return [c for c in clients() if 'Inventor' in c['title']][0]


def shot(path):
    subprocess.run([HC, GRIM, path], check=True)
    return Image.open(path).convert('RGB')


def phys(box):
    """layout (logical) box -> screenshot pixels"""
    return tuple(int(v * SCALE) for v in box)


def page_box(c):
    """the lower right part of the WebView, where only the page is drawn"""
    (x, y), (w, h) = c['at'], c['size']
    return phys((x + w * 0.3, y + h * 0.5, x + w * 0.9, y + h * 0.9))


def pixels(img):
    return list(img.get_flattened_data() if hasattr(img, 'get_flattened_data') else img.getdata())
