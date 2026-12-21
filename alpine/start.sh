#!/bin/sh
# lxcc login, then an interactive shell
D=${LXDIR:-/etc/lxcc}
. "$D/shrc"
hash_pw() { printf '%s\n' "$1" | mkpasswd -m sha512 -S "$2" -P 0; }
ask_hidden() { printf '%s' "$1"; stty -echo 2>/dev/null; IFS= read -r REPLY || exit 1; stty echo 2>/dev/null; echo; }
trap 'stty echo 2>/dev/null; exit 1' INT TERM
logo
while [ ! -s "$D/account" ]; do
    echo "Create account"
    printf 'Username: '; IFS= read -r u || exit 1
    case $u in ''|*[!a-z0-9_-]*) echo "Use a-z 0-9."; continue;; esac
    ask_hidden "New password (8+, a-z and 0-9): "; p=$REPLY
    case $p in *[0-9]*) ;; *) echo "Weak password."; continue;; esac
    case $p in *[a-zA-Z]*) ;; *) echo "Weak password."; continue;; esac
    [ ${#p} -ge 8 ] || { echo "Weak password."; continue; }
    ask_hidden "Repeat: "; [ "$p" = "$REPLY" ] || { echo "No match."; continue; }
    s=$(head -c 64 /dev/urandom | tr -dc 'a-zA-Z0-9' | head -c 16)
    (umask 077; printf '%s\n%s\n%s\n' "$u" "$s" "$(hash_pw "$p" "$s")" > "$D/account")
done
{ read -r USERNAME; read -r SALT; read -r HASH; } < "$D/account"
fails=0
while [ ! -f "$D/autologin" ]; do
    printf 'lxcc login: '; IFS= read -r u || exit 1
    ask_hidden "password: "
    [ "$u" = "$USERNAME" ] && [ "$(hash_pw "$REPLY" "$SALT")" = "$HASH" ] && break
    echo "Login failed."
    fails=$((fails+1))
    [ $fails -ge 3 ] && { echo "Locked for 30s."; trap '' INT; sleep 30; trap 'stty echo; exit 1' INT; fails=0; }
done
trap - INT TERM
unset REPLY p HASH SALT
export LXUSER=$USERNAME ENV="$D/shrc"
logo
exec /bin/sh -i
