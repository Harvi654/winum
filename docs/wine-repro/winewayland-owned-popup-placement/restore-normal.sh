# Verify the original normal-session recovery format, including interrupted restores.
# AI-assisted (Codex), LGPL-2.1-or-later.
restore_normal() (
    set -uo pipefail
    local file=$1 server=$2 wine=${2%/*}/wine border header prefix expected value last prior
    local metrics='HKCU\Control Panel\Desktop\WindowMetrics'
    local key='HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11 Driver'
    local -a lines
    export WINESERVER="$server" WINELOADER="$wine" WINEDEBUG=-all LC_ALL=C
    unset DISPLAY WINEARCH WINEDLLPATH WINEPATH
    mapfile -t lines < "$file" || return 1
    printf -v header 'export WINEPREFIX=%q WINESERVER=%q WINELOADER=%q WINEDEBUG=-all' "$WINEPREFIX" "$server" "$wine"
    [[ ${#lines[@]} == 5 || ${#lines[@]} == 6 ]] || return 1
    [[ ${lines[0]} == '#!/usr/bin/env bash' && ${lines[1]} == 'set -eu' &&
       ${lines[2]} == 'unset DISPLAY' && ${lines[3]} == "$header" ]] || return 1
    printf -v prefix '%q ' "$wine" reg add "$metrics" /v BorderWidth /t REG_SZ /d
    border=${lines[4]#"$prefix"}
    border=${border%" /f "}
    [[ $border =~ ^-?[0-9]+$ && ${lines[4]} == "$prefix$border /f " ]] || return 1
    last=${lines[5]-}
    printf -v expected '%q ' "$wine" reg delete "$key" /v EmulateModeset /f
    printf -v prefix '%q ' "$wine" reg add "$key" /v EmulateModeset /t REG_SZ /d
    if [[ -z $last ]]; then
        prior=n
    elif [[ $last == "$expected" ]]; then
        prior=absent
    else
        prior=${last#"$prefix"}
        prior=${prior%" /f "}
        [[ $last == "$prefix$prior /f " && $prior =~ ^[yYnN01]$ ]] || return 1
    fi
    reg_normal() { "$wine" reg "$@"; }
    reg_normal add "$metrics" /v BorderWidth /t REG_SZ /d "$border" /f || return 1
    value=$(reg_normal query "$metrics" /v BorderWidth) || return 1
    grep -Eq "^[[:space:]]*BorderWidth[[:space:]]+REG_SZ[[:space:]]+$border[[:space:]]*$" <<<"$value" || return 1
    echo "BorderWidth_restored=$border"
    if [[ $prior == absent ]]; then
        if value=$(reg_normal query "$key" /v EmulateModeset 2>&1); then
            reg_normal delete "$key" /v EmulateModeset /f || return 1
            if value=$(reg_normal query "$key" /v EmulateModeset 2>&1); then return 1; fi
        fi
        [[ $value == *'Unable to find the specified registry value'* ||
           $value == *'Unable to find the specified registry key'* ]] || return 1
    else
        reg_normal add "$key" /v EmulateModeset /t REG_SZ /d "$prior" /f || return 1
        value=$(reg_normal query "$key" /v EmulateModeset) || return 1
        grep -Eq "^[[:space:]]*EmulateModeset[[:space:]]+REG_SZ[[:space:]]+$prior[[:space:]]*$" <<<"$value" || return 1
    fi
    echo "EmulateModeset_restored=$prior"
)
