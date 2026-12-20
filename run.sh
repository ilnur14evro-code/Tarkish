set -eu
cd "$(dirname "$0")"
clang++ -O3 -std=c++20 game.cpp -o tarkish
./tarkish --test
exec ./tarkish
