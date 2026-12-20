# Switch interactive terminal sessions to Fish while keeping non-interactive
# and graphical login scripts (SDDM / KDE Plasma Wayland) on POSIX bash/sh.
case "$-" in
    *i*)
        if [ -n "${BASH_VERSION:-}" ] && [ -t 0 ] && [ -t 1 ] && [ -x /usr/bin/fish ] && [ -z "${SIRAJ_NO_FISH:-}" ]; then
            parent_cmd=$(ps -o comm= -p "$PPID" 2>/dev/null || true)
            if [ "${parent_cmd}" != "fish" ]; then
                export SHELL=/usr/bin/fish
                exec /usr/bin/fish
            fi
        fi
        ;;
esac
