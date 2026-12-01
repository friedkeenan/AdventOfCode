export module advent:math;

import std;

import :concepts;

namespace advent {

    struct _pow_fn {
        template<std::integral Base, std::integral Exponent>
        [[nodiscard]]
        static constexpr Base operator ()(Base base, Exponent exponent) noexcept {
            /* This is a binary pow implementation. */

            [[assume(exponent >= 0)]];

            if (exponent == 0) {
                return 1;
            }

            Base result = 1;
            while (true) {
                if (exponent % 2 == 1) {
                    /* If the exponent is odd, we multiply by the base an extra time. */
                    result *= base;
                }

                exponent /= 2;
                if (exponent <= 0) {
                    return result;
                }

                /* Halve the exponent, so square the base to be used for the next odd exponent. */
                base *= base;
            }
        }
    };

    export constexpr inline auto pow = _pow_fn{};

    struct _floor_sqrt_fn {
        template<std::integral T>
        [[nodiscard]]
        static constexpr T operator ()(const T num) noexcept {
            [[assume(num >= 0)]];

            /* NOTE: We use binary search to find the floored square root. */

            T low  = 0;
            T high = num;

            while (true) {
                const auto midpoint = std::midpoint(low, high);

                const auto squared = midpoint * midpoint;
                if (squared == num) {
                    return midpoint;
                }

                if (squared < num) {
                    const auto next_squared = (midpoint + 1) * (midpoint + 1);

                    if (next_squared > num) {
                        return midpoint;
                    }

                    low = midpoint + 1;
                } else {
                    high = midpoint - 1;
                }
            }
        }
    };

    export constexpr inline auto floor_sqrt = _floor_sqrt_fn{};

    static_assert(advent::floor_sqrt(0)  == 0);
    static_assert(advent::floor_sqrt(1)  == 1);
    static_assert(advent::floor_sqrt(2)  == 1);
    static_assert(advent::floor_sqrt(25) == 5);
    static_assert(advent::floor_sqrt(30) == 5);

    struct _ceil_sqrt_fn {
        template<std::integral T>
        [[nodiscard]]
        static constexpr T operator ()(const T num) noexcept {
            [[assume(num >= 0)]];

            /* NOTE: We use binary search to find the ceiled square root. */

            T low  = 0;
            T high = num;

            while (true) {
                const auto midpoint = std::midpoint(low, high);

                const auto squared = midpoint * midpoint;
                if (squared == num) {
                    return midpoint;
                }

                if (squared < num) {
                    low = midpoint + 1;
                } else {
                    const auto last_squared = (midpoint - 1) * (midpoint - 1);

                    if (last_squared < num) {
                        return midpoint;
                    }

                    high = midpoint - 1;
                }
            }
        }
    };

    export constexpr inline auto ceil_sqrt = _ceil_sqrt_fn{};

    static_assert(advent::ceil_sqrt(0)  == 0);
    static_assert(advent::ceil_sqrt(1)  == 1);
    static_assert(advent::ceil_sqrt(2)  == 2);
    static_assert(advent::ceil_sqrt(25) == 5);
    static_assert(advent::ceil_sqrt(30) == 6);

    struct _abs_fn {
        template<advent::arithmetic T>
        [[nodiscard]]
        static constexpr auto operator ()(const T num) noexcept {
            if constexpr (advent::unsigned_type<T>) {
                return num;
            } else {
                if (num < 0) {
                    return -num;
                }

                return num;
            }
        }
    };

    export constexpr inline auto abs = _abs_fn{};

    static_assert(advent::abs(-1) == 1);
    static_assert(advent::abs(1)  == 1);
    static_assert(advent::abs(0)  == 0);

    static_assert(advent::abs(1u) == 1u);
    static_assert(advent::abs(0u) == 0u);

    struct _gcd_fn {
        template<std::integral A, std::integral B>
        [[nodiscard]]
        static constexpr auto operator ()(A a, B b) noexcept {
            using Common = std::common_type_t<A, B>;

            while (true) {
                if (a == 0) {
                    return Common{b};
                }

                b %= a;

                if (b == 0) {
                    return Common{a};
                }

                a %= b;
            }
        }
    };

    export constexpr inline auto gcd = _gcd_fn{};

    static_assert(advent::gcd(12, 6) == 6);
    static_assert(advent::gcd(12, 9) == 3);

    static_assert(advent::gcd(0, 9) == 9);
    static_assert(advent::gcd(0, 0) == 0);

    struct _lcm_fn {
        template<std::integral A, std::integral B>
        [[nodiscard]]
        static constexpr auto operator ()(const A a, const B b) noexcept {
            const auto gcd = advent::gcd(a, b);

            using Common = decltype(gcd);

            if (gcd == 0) {
                return Common{};
            }

            return Common{(a / gcd) * b};
        }
    };

    export constexpr inline auto lcm = _lcm_fn{};

    static_assert(advent::lcm(12, 6) == 12);
    static_assert(advent::lcm(12, 9) == 36);

    static_assert(advent::lcm(0, 9) == 0);
    static_assert(advent::lcm(0, 0) == 0);

    struct _modulo_fn {
        template<std::integral Dividend, std::integral Divisor>
        [[nodiscard]]
        static constexpr auto operator ()(const Dividend dividend, const Divisor divisor) noexcept {
            using Common = std::common_type_t<Dividend, Divisor>;

            return Common{(dividend % divisor + divisor) % divisor};
        }
    };

    export constexpr inline auto modulo = _modulo_fn{};

    static_assert(advent::modulo(5,   10) == 5);
    static_assert(advent::modulo(15,  10) == 5);
    static_assert(advent::modulo(-5,  10) == 5);
    static_assert(advent::modulo(-15, 10) == 5);

    /*
        NOTE: I would maybe prefer to have this
        return iterators rather than values, but
        my current GCC implementation does not
        support non-trivial elements of 'std::inplace_vector'
        at compile-time, and iterator types may
        not be (and commonly are not) trivial.
    */
    export template<
        std::size_t NumMaxes,

        std::ranges::forward_range Rng,
        typename Proj = std::identity,

        std::indirect_strict_weak_order<
            std::projected<std::ranges::iterator_t<Rng>, Proj>
        > Comp = std::ranges::less
    >
    requires (
        std::constructible_from<
            std::ranges::range_value_t<Rng>,
            std::ranges::range_reference_t<Rng>
        >

        and std::assignable_from<
            std::ranges::range_value_t<Rng> &,
            std::ranges::range_reference_t<Rng>
        >

        and std::movable<std::ranges::range_value_t<Rng>>
    )
    constexpr auto max_elements(Rng &&rng, Comp comp = {}, Proj proj = {}) -> std::inplace_vector<std::ranges::range_value_t<Rng>, NumMaxes>
    {
        if constexpr (NumMaxes == 0) {
            return {};
        } else {
            auto it = std::ranges::begin(rng);
            const auto end = std::ranges::end(rng);

            auto maxes = std::inplace_vector<std::ranges::range_value_t<Rng>, NumMaxes>();

            for (; it != end; ++it) {
                if (maxes.size() < NumMaxes) {
                    maxes.push_back(*it);

                    continue;
                }

                const auto min_of_maxes = std::ranges::min_element(maxes, comp, proj);

                if (std::invoke(comp, std::invoke(proj, *min_of_maxes), std::invoke(proj, *it))) {
                    *min_of_maxes = *it;
                }
            }

            return maxes;
        }
    }

    export template<
        std::size_t NumMins,

        std::ranges::forward_range Rng,
        typename Proj = std::identity,

        std::indirect_strict_weak_order<
            std::projected<std::ranges::iterator_t<Rng>, Proj>
        > Comp = std::ranges::less
    >
    requires (
        std::constructible_from<
            std::ranges::range_value_t<Rng>,
            std::ranges::range_reference_t<Rng>
        >

        and std::assignable_from<
            std::ranges::range_value_t<Rng> &,
            std::ranges::range_reference_t<Rng>
        >

        and std::movable<std::ranges::range_value_t<Rng>>
    )
    constexpr auto min_elements(Rng &&rng, Comp comp = {}, Proj proj = {}) -> std::inplace_vector<std::ranges::range_value_t<Rng>, NumMins>
    {
        if constexpr (NumMins == 0) {
            return {};
        } else {
            auto it = std::ranges::begin(rng);
            const auto end = std::ranges::end(rng);

            auto mins = std::inplace_vector<std::ranges::range_value_t<Rng>, NumMins>();

            for (; it != end; ++it) {
                if (mins.size() < NumMins) {
                    mins.push_back(*it);

                    continue;
                }

                const auto max_of_mins = std::ranges::max_element(mins, comp, proj);

                if (std::invoke(comp, std::invoke(proj, *it), std::invoke(proj, *max_of_mins))) {
                    *max_of_mins = *it;
                }
            }

            return mins;
        }
    }

}
