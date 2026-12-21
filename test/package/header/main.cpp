#include <yk/cats.hpp>

#include <functional>
#include <vector>

int main() { return yk::cats::fold(std::plus<unsigned>(), std::vector<unsigned>{1u, 2u}) == 3u ? 0 : 1; }
