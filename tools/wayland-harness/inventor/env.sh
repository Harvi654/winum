# Settings of the Inventor end-to-end test, sourced by the scripts here.
# INV_TEST     the test copy of the state: data/, state/ and cache/ are used as
#              XDG_DATA_HOME, XDG_STATE_HOME and XDG_CACHE_HOME of Inventor.
#              Make it from a copy of your own state (it contains your
#              sign-in), never point it at the state you work with.
# INV_SCALE    output scale of the nested Hyprland (hyprland.lua).
source "$(dirname "${BASH_SOURCE[0]}")/../env.sh"
INV_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
HC=$WLT_DIR/hc.sh
: "${INV_TEST:=$WLT_STATE/inv-xdg}"
: "${INV_SCALE:=1.25}"
GRIM=$(command -v grim || echo "$(nix build --no-link --print-out-paths nixpkgs#grim)/bin/grim")
export WLT_DIR WLT_STATE INV_TEST INV_SCALE GRIM HC
