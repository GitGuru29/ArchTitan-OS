#
# ~/.bashrc
#

# If not running interactively, don't do anything
[[ $- != *i* ]] && return

alias ls='ls --color=auto'
alias ll='ls -l --color=auto'
alias grep='grep --color=auto'
alias ai='titan-ai'
alias update='sudo pacman -Syu && (command -v tpac >/dev/null 2>&1 && sudo tpac -Syu || true)'
alias tupdate='sudo tpac -Syu'
alias install='sudo pacman -S'
alias remove='sudo pacman -Rns'

# Editor
export EDITOR='nvim'
export VISUAL='nvim'

# Show system summary if installed
if command -v fastfetch >/dev/null 2>&1; then
    fastfetch
elif command -v titanfetch >/dev/null 2>&1; then
    titanfetch
fi

# Starship prompt (if installed)
if command -v starship &> /dev/null; then
    eval "$(starship init bash)"
else
    PS1='[\u@\h \W]\$ '
fi
