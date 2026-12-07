# Splashy Suite — Semantic Wired Prompt & Syntax Theme for Fish
# Colors follow ~/.config/splashy/shell-colors.fish (synced live by splashy-theme-manager)

# Defaults (Obsidian/Ash/White + Wired Purple + Steel Blue + Sparse Crimson)
set -g SPLASHY_FG e6e2ee
set -g SPLASHY_MUTED 766d8a
set -g SPLASHY_BLUE 8da8db
set -g SPLASHY_PURPLE b599d6
set -g SPLASHY_RED d46378
set -g SPLASHY_LILAC d6c8e0
set -g SPLASHY_SEL 4d3e66

if test -f ~/.config/splashy/shell-colors.fish
    source ~/.config/splashy/shell-colors.fish
else
    set -g fish_color_normal $SPLASHY_FG
    set -g fish_color_command f2eff8
    set -g fish_color_keyword $SPLASHY_PURPLE
    set -g fish_color_param $SPLASHY_BLUE
    set -g fish_color_option 9ec2db
    set -g fish_color_quote $SPLASHY_LILAC
    set -g fish_color_redirection $SPLASHY_PURPLE
    set -g fish_color_operator $SPLASHY_BLUE
    set -g fish_color_comment $SPLASHY_MUTED
    set -g fish_color_autosuggestion $SPLASHY_MUTED
    set -g fish_color_error $SPLASHY_RED
    set -g fish_color_selection --background=$SPLASHY_SEL
    set -g fish_color_search_match --background=$SPLASHY_SEL
end

function fish_greeting
    if status is-interactive; and type -q wired
        wired
    end
end

function _splashy_git_segment
    command git rev-parse --is-inside-work-tree >/dev/null 2>&1; or return
    set -l branch (command git symbolic-ref --short HEAD 2>/dev/null; or command git rev-parse --short HEAD 2>/dev/null)
    test -n "$branch"; or return
    set -l dirty (command git status --porcelain 2>/dev/null | head -n 1)
    set_color $SPLASHY_MUTED
    echo -n " ("
    set_color $SPLASHY_PURPLE
    echo -n "$branch"
    if test -n "$dirty"
        set_color $SPLASHY_RED
        echo -n "*"
    end
    set_color $SPLASHY_MUTED
    echo -n ")"
end

function fish_prompt
    set -l last_status $status
    if test -f ~/.config/splashy/shell-colors.fish
        source ~/.config/splashy/shell-colors.fish
    end

    # Line 1: ╭─ user@host ~/dir (git)
    set_color $SPLASHY_MUTED
    echo -n "╭─ "
    set_color --bold $SPLASHY_FG
    echo -n (whoami)
    set_color normal
    set_color $SPLASHY_MUTED
    echo -n "@"
    set_color $SPLASHY_PURPLE
    echo -n (prompt_hostname)
    echo -n " "
    set_color $SPLASHY_BLUE
    echo -n (prompt_pwd)
    _splashy_git_segment
    echo ""

    # Line 2: ╰─▸ (turns sparse crimson ONLY on error)
    set_color $SPLASHY_MUTED
    echo -n "╰─"
    if test $last_status -ne 0
        set_color --bold $SPLASHY_RED
        echo -n "[$last_status] ▸ "
    else
        set_color --bold $SPLASHY_FG
        echo -n "▸ "
    end
    set_color normal
end

function fish_right_prompt
    if test -n "$CMD_DURATION"; and test $CMD_DURATION -gt 1500
        set -l secs (math -s1 "$CMD_DURATION / 1000")
        set_color $SPLASHY_PURPLE
        echo -n "{$secs}s "
    end
    set_color $SPLASHY_MUTED
    echo -n (date "+%H:%M")
    set_color normal
end
