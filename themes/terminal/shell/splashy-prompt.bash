# Splashy Suite — Semantic Wired Prompt for Bash
# Source from ~/.bashrc; follows ~/.config/splashy/shell-colors.env live!

_splashy_bash_prompt() {
    local last_status=$?
    local SPLASHY_FG_RGB="230;226;238"
    local SPLASHY_MUTED_RGB="118;109;138"
    local SPLASHY_BLUE_RGB="141;168;219"
    local SPLASHY_PURPLE_RGB="181;153;214"
    local SPLASHY_RED_RGB="212;99;120"

    if [[ -f "$HOME/.config/splashy/shell-colors.env" ]]; then
        # shellcheck disable=SC1091
        source "$HOME/.config/splashy/shell-colors.env"
    fi

    local C_FG="\[\033[38;2;${SPLASHY_FG_RGB}m\]"
    local C_MUT="\[\033[38;2;${SPLASHY_MUTED_RGB}m\]"
    local C_BLU="\[\033[38;2;${SPLASHY_BLUE_RGB}m\]"
    local C_PUR="\[\033[38;2;${SPLASHY_PURPLE_RGB}m\]"
    local C_RED="\[\033[38;2;${SPLASHY_RED_RGB}m\]"
    local C_BLD="\[\033[1m\]"
    local C_RST="\[\033[0m\]"

    local git_seg=""
    if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        local br
        br="$(git symbolic-ref --short HEAD 2>/dev/null || git rev-parse --short HEAD 2>/dev/null)"
        if [[ -n "$br" ]]; then
            local dirty=""
            [[ -n "$(git status --porcelain 2>/dev/null | head -n 1)" ]] && dirty="${C_RED}*"
            git_seg=" ${C_MUT}(${C_PUR}${br}${dirty}${C_MUT})"
        fi
    fi

    local arrow="${C_BLD}${C_FG}▸${C_RST} "
    if [[ "$last_status" -ne 0 ]]; then
        arrow="${C_BLD}${C_RED}[${last_status}] ▸${C_RST} "
    fi

    PS1="${C_MUT}╭─ ${C_BLD}${C_FG}\u${C_RST}${C_MUT}@${C_PUR}\h ${C_BLU}\w${git_seg}\n${C_MUT}╰─${arrow}"
}

if [[ "${PROMPT_COMMAND:-}" != *"_splashy_bash_prompt"* ]]; then
    PROMPT_COMMAND="_splashy_bash_prompt${PROMPT_COMMAND:+;$PROMPT_COMMAND}"
fi
