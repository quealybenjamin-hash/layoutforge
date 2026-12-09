#!/usr/bin/env bash
# Build and run the generator tests with plain g++. No Geode SDK needed,
# because the generator only produces level strings.
set -euo pipefail
cd "$(dirname "$0")"
g++ -std=c++23 -Wall -Wextra -I../src generator_test.cpp ../src/Generator.cpp -o /tmp/layoutforge-test
/tmp/layoutforge-test
