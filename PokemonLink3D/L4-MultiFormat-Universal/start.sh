#!/bin/bash
set -e
cd "$(dirname "$0")"
chmod +x PokemonLink.L4
echo "Abre http://127.0.0.1:8766/"
exec ./PokemonLink.L4
