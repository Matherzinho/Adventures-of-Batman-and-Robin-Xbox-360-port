#!/usr/bin/env bash
# Prepara as arvores de trabalho: clona o port de PC e o motor nos commits fixados e aplica patches/.
# Prepares the working trees: clones the PC port and the engine at pinned commits and applies patches/.
# Uso / usage: ./setup.sh        (B360=/pasta muda o destino; o padrao e' ~/b360)
set -euo pipefail
B=${B360:-$HOME/b360}
HERE=$(cd "$(dirname "$0")" && pwd)

fetch() { # pasta, repositorio, commit, patch
	if [ -d "$B/$1" ]; then
		[ -f "$B/$1/.b360-patched" ] || { echo "$B/$1 ja existe e nao foi criada por este script" >&2; exit 1; }
		echo "$1: pronto"; return
	fi
	rm -rf "$B/$1.tmp"
	git clone -q "https://github.com/crabsmack/$2" "$B/$1.tmp"
	git -C "$B/$1.tmp" -c advice.detachedHead=false checkout -q "$3"
	git -C "$B/$1.tmp" apply --whitespace=nowarn "$HERE/patches/$4"
	touch "$B/$1.tmp/.b360-patched"
	mv "$B/$1.tmp" "$B/$1"
	echo "$1: pronto ($3)"
}
mkdir -p "$B"
fetch pc batmanrobin-pc d9e6b7fc5fdc4169bf714dd416bd30a6b27e6325 batmanrobin-pc-xbox360.patch
fetch engine segagenesisrecomp f1a859b619fea553bf24e7d1e9fd00c7ede622da segagenesisrecomp-xbox360.patch
