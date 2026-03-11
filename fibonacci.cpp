#include <iostream>
#include <utility>

constexpr unsigned N{ 17 };

consteval std::pair<unsigned, unsigned> fibonacci_impl(unsigned n) {
	if (n <= 1) 
		return { n != 0, 1 };

	const auto [m1, m2] = fibonacci_impl(n - 1);
	return { m2, m1 + m2 };
}

/*
 * Zero-indexed
 */
consteval int fibonacci(int n) {
	return fibonacci_impl(n).second;
}

int main(int argc, char** args) {
	std::cout << "fibonacci(" << N << "): " << fibonacci(N) << std::endl;
}
