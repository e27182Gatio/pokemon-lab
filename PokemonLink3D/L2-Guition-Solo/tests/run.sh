#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python -c 'import sys;sys.path.insert(0,"../L2-SIM-Dual/scripts");import sim_client;open(sys.argv[1],"wb").write(sim_client.make_pk3("totodile",True,100))' "$tmp/sample.pk3"
g++ -std=c++17 -fsanitize=undefined -fno-sanitize-recover=all -Isrc -I../L2-SIM-Dual/include tests/transfer.cpp -o "$tmp/test"
"$tmp/test" "${1:-$tmp/sample.pk3}"
python -m unittest discover -s ../L2-SIM-Dual/tests -p test_inventory.py
python tests/backup_test.py "${1:-$tmp/sample.pk3}"
g++ -std=c++17 -fsanitize=undefined -fno-sanitize-recover=all -Isrc -I../L2-SIM-Dual/include tests/index.cpp -o "$tmp/index"
"$tmp/index" "${1:-$tmp/sample.pk3}"
python tests/link_test.py "${1:-$tmp/sample.pk3}"
g++ -std=c++17 -fsanitize=undefined -fno-sanitize-recover=all -Isrc -I../L2-SIM-Dual/include tests/receipt15.cpp -o "$tmp/receipt"
"$tmp/receipt"
python tests/switch_test.py "${1:-$tmp/sample.pk3}"
g++ -std=c++17 -fsanitize=undefined -fno-sanitize-recover=all -Isrc tests/radio16.cpp -o "$tmp/radio"
"$tmp/radio"
g++ -std=c++17 -fsanitize=undefined -fno-sanitize-recover=all -Isrc -I../L2-SIM-Dual/include tests/files17.cpp -o "$tmp/files"
"$tmp/files" "${1:-$tmp/sample.pk3}"
python tests/import17.py "$tmp/files"
python tests/test_banco22.py
python tests/test_wifi23.py
