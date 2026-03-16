#include <array>
#include <cstdint>
#include <format>
#include <iostream>
#include <optional>
#include <utility>

namespace modularinv {
struct BezoutCoeffs {
	uint32_t gcd{};
	int64_t coeff1{};
	int64_t coeff2{};
};

/*
 * Get the bezout coefficients and greatest common divisor
 * of two non-zero positive integers.
 */
std::optional<BezoutCoeffs> consteval bezout_coeffs(uint32_t input1, uint32_t input2) {
	if (input1 == 0 || input2 == 0)
		return std::nullopt;

	bool swapped = input1 < input2;
	if (swapped)
		std::swap(input1, input2);

	std::array<BezoutCoeffs, 2> steps{{
		{ input1, 1, 0 },
		{ input2, 0, 1 }
	}};
	bool cur_step{ 0 };

	while (true) {
		int64_t d = steps[cur_step].gcd / steps[!cur_step].gcd;
		int64_t r = steps[cur_step].gcd % steps[!cur_step].gcd;

		/*
		 *  We are tracking the working remainder in the gcd field
		 *  of the result. After the final step it will contain the
		 *  actual greatest common divisor.
		 */
		steps[cur_step].gcd = r;
		steps[cur_step].coeff1 = steps[!cur_step].coeff1 * -d + steps[cur_step].coeff1;
		steps[cur_step].coeff2 = steps[!cur_step].coeff2 * -d + steps[cur_step].coeff2;

		if (r == 0 || r == 1) {
			auto result = steps[r ? cur_step : !cur_step];
			if (swapped)
				std::swap(result.coeff1, result.coeff2);
			return result;
		}

		cur_step = !cur_step;
	}
}

/*
 * Get the modular inverse of a value in a modulus.
 *
 * Returns the smallest eligible positive integer.
 */
consteval std::optional<uint32_t> modular_inv(uint32_t value, uint32_t modulus) {
	/*
	 * I was going to use bezout_coeffs for this, but it's 
	 * marginally more efficient to duplicate the logic without 
	 * calculating the second coefficient, which we don't need.
	 */

	if (value == 0 || modulus <= 1)
		return std::nullopt;

	std::array<std::pair<uint32_t, int64_t>, 2> steps = {{
		{ value,   1 },
		{ modulus, 0 }
	}};
	bool cur_step{ 0 };

	while (true) {
		int32_t d = steps[cur_step].first / steps[!cur_step].first;
		int32_t r = steps[cur_step].first % steps[!cur_step].first;

		steps[cur_step].first  = r;
		steps[cur_step].second = steps[!cur_step].second * -d + steps[cur_step].second;

		/*
		 * If GCD is not 1, there is no modular inverse
		 */
		if (steps[cur_step].first == 0)
			return std::nullopt;

		if (steps[cur_step].first == 1) {
			/*
			 * Return the modular inverse in its canonical form,
			 * which is the smallest eligible positive integer.
			 */
			return steps[cur_step].second >= 0
				? static_cast<uint32_t>(steps[cur_step].second)
				: static_cast<uint32_t>(steps[cur_step].second + modulus);
		}

		cur_step = !cur_step;
	}
}
} /* namespace modularinv */

int main() {
	/*
	 * Coeffs, GCD == 3
	 */
	{
		constexpr uint32_t value1 = 18446712;
		constexpr uint32_t value2 = 3225;

		constexpr auto result = modularinv::bezout_coeffs(value1, value2);

		std::cout << std::format(
			"{}({}) + {}({}) = {}",
			value1,
			result->coeff1,
			value2,
			result->coeff2,
			result->gcd) << std::endl;
	}

	/*
	 * Coeffs, GCD == 1 (coprime)
	 */
	{
		constexpr uint32_t value1 = 184462124;
		constexpr uint32_t value2 = 29391237;

		constexpr auto result = modularinv::bezout_coeffs(value1, value2);

		std::cout << std::format(
			"{}({}) + {}({}) = {}",
			value1,
			result->coeff1,
			value2,
			result->coeff2,
			result->gcd) << std::endl;
	}

	/*
	 * Modular inverse
	 */
	{
		constexpr uint32_t value   = 123123;
		constexpr uint32_t modulus = 3213144527;
		
		constexpr auto result = modularinv::modular_inv(value, modulus);

		std::cout << std::format(
			"{}({}) ≡ 1 (mod {})",
			value,
			*result,
			modulus) << std::endl;
	}
}
