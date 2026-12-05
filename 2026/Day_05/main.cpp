import std;
import advent;

struct Button {
    using Digit = std::uint8_t;

    struct Concat {
        Digit digit;

        constexpr auto press(this const Concat self, const std::size_t current) -> std::size_t {
            return current * 10 + self.digit;
        }

        constexpr auto operator <=>(const Concat &) const = default;
    };

    struct Multiply {
        Digit digit;

        constexpr auto press(this const Multiply self, const std::size_t current) -> std::size_t {
            return current * self.digit;
        }

        constexpr auto operator <=>(const Multiply &) const = default;
    };

    struct Divide {
        Digit digit;

        constexpr auto press(this const Divide self, const std::size_t current) -> std::size_t {
            return current / self.digit;
        }

        constexpr auto operator <=>(const Divide &) const = default;
    };

    struct Replace {
        Digit old_digit;
        Digit new_digit;

        constexpr auto press(this const Replace self, const std::size_t current) -> std::size_t {
            if (current == 0 and self.old_digit == 0) {
                return self.new_digit;
            }

            std::size_t result = 0;

            std::size_t raised_base = 1;
            for (const auto digit : advent::views::reverse_digits_of(current, 10uz)) {
                if (digit == self.old_digit) {
                    result += raised_base * self.new_digit;
                } else {
                    result += raised_base * digit;
                }

                raised_base *= 10;
            }

            return result;
        }

        constexpr auto operator <=>(const Replace &) const = default;
    };

    struct Octal {
        constexpr auto press(this Octal, const std::size_t current) -> std::size_t {
            std::size_t result = 0;

            std::size_t raised_base = 1;
            for (const auto digit : advent::views::reverse_digits_of(current, 8uz)) {
                result += raised_base * digit;

                raised_base *= 10;
            }

            return result;
        }

        constexpr auto operator <=>(const Octal &) const = default;
    };

    struct Backspace {
        constexpr auto press(this Backspace, const std::size_t current) -> std::size_t {
            return current / 10;
        }

        constexpr auto operator <=>(const Backspace &) const = default;
    };

    /* We could use reflection to gather these... but meh. */
    using _storage_t = std::variant<
        Concat,
        Multiply,
        Divide,
        Replace,
        Octal,
        Backspace
    >;

    _storage_t _storage;

    template<std::input_iterator It>
    requires (std::same_as<std::iter_value_t<It>, char>)
    static constexpr auto ParseAndAdvance(It &it) -> Button {
        [[assume(*it == '[')]];
        ++it;

        const auto button = [&]() -> Button {
            switch (*it) {
                case '*': {
                    ++it;

                    const auto digit = static_cast<Digit>(advent::digit_from_char(*it));

                    ++it;

                    return {Multiply{digit}};
                } break;

                case '/': {
                    ++it;

                    const auto digit = static_cast<Digit>(advent::digit_from_char(*it));

                    ++it;

                    return {Divide{digit}};
                } break;

                case 'o': {
                    /* Advance the other letters. */
                    ++it;
                    ++it;
                    ++it;

                    return {Octal{}};
                } break;

                case 'b': {
                    /* Advance the other letters. */
                    ++it;
                    ++it;
                    ++it;
                    ++it;

                    return {Backspace{}};
                } break;

                default: {
                    const auto digit = static_cast<Digit>(advent::digit_from_char(*it));

                    ++it;
                    if (*it != '-') {
                        return {Concat{digit}};
                    }

                    /* Advance the rest of the arrow. */
                    ++it;
                    ++it;

                    const auto new_digit = static_cast<Digit>(advent::digit_from_char(*it));

                    ++it;

                    return {Replace{digit, new_digit}};
                } break;
            }
        }();

        [[assume(*it == ']')]];
        ++it;

        return button;
    }

    constexpr auto press(this const Button self, const std::size_t current) -> std::size_t {
        return self._storage.visit([&](const auto button) {
            return button.press(current);
        });
    }

    constexpr auto operator <=>(const Button &) const = default;
};

template<typename T>
concept DisplayChecker = std::copy_constructible<T> and requires {
    { std::invoke(std::declval<T &>(), std::declval<const std::size_t &>()) } -> std::same_as<bool>;
};

struct FancyMicrowave {
    std::size_t _display = 0;

    constexpr auto press(this FancyMicrowave &self, const Button button) -> void {
        self._display = button.press(self._display);
    }

    template<std::size_t MaxDigits>
    constexpr auto limited_press(this FancyMicrowave &self, const Button button) -> void {
        static constexpr auto DisplayLimit = advent::pow(10uz, MaxDigits);

        const auto new_display = button.press(self._display);

        if (new_display < DisplayLimit) {
            self._display = new_display;
        }
    }

    template<std::size_t MaxDigits, DisplayChecker Checker>
    constexpr auto keep_pressing(this FancyMicrowave self, const std::span<const Button> buttons, Checker checker) -> void {
        std::size_t old_display = self._display;

        for (const auto button : buttons) {
            self.limited_press<MaxDigits>(button);

            /* NOTE: This check isn't necessary, but it saves ~8 milliseconds. */
            if (self._display == old_display) {
                continue;
            }

            if (std::invoke(checker, std::as_const(self._display))) {
                self._display = old_display;

                continue;
            }

            self.keep_pressing<MaxDigits>(buttons, checker);

            self._display = old_display;
        }
    }

    constexpr auto display(this const FancyMicrowave self) -> std::size_t {
        return self._display;
    }
};

template<std::size_t RepeatCount = 1>
constexpr auto parse_buttons(const std::string_view buttons) -> std::vector<Button> {
    std::vector<Button> result;

    /* Reserving the number of buttons upfront saves ~10-20 microseconds. */
    result.reserve(RepeatCount * std::ranges::count(buttons, '['));

    auto it = buttons.begin();
    while (it != buttons.end()) {
        const auto button = Button::ParseAndAdvance(it);

        /* We add each button multiple times for easier permutation-finding. */
        for (auto _ : std::views::indices(RepeatCount)) {
            result.push_back(button);
        }

        /*
            Advance past the trailing whitespace.

            This includes the final trailing newline.
        */
        ++it;
    }

    return result;
}

template<std::size_t MaxPresses>
constexpr auto sum_reachable_displays(const std::string_view buttons_description) -> std::size_t {
    auto buttons = parse_buttons<MaxPresses>(buttons_description);

    std::ranges::sort(buttons);

    std::flat_set<std::size_t> reachable_displays;

    while (true) {
        auto microwave = FancyMicrowave{};
        for (const auto i : std::views::indices(MaxPresses)) {
            microwave.press(buttons[i]);

            /*
                The in-progress displays will cover the
                permutations with less buttons than 'MaxPresses'.
            */
            reachable_displays.insert(microwave.display());
        }

        /*
            Reversing the suffix before 'next_permutation'
            will give us every permuation of size 'MaxPresses'.
        */
        std::ranges::reverse(buttons.begin() + MaxPresses, buttons.end());

        const auto result = std::ranges::next_permutation(buttons);
        if (not result.found) {
            break;
        }
    }

    return std::ranges::fold_left(reachable_displays, 0uz, std::plus{});
}

template<std::size_t MaxDigits>
constexpr auto sum_limited_displays(const std::string_view buttons_description) -> std::size_t {
    auto buttons = parse_buttons(buttons_description);

    std::flat_set<std::size_t> reachable_displays;

    const auto microwave = FancyMicrowave{};

    microwave.keep_pressing<MaxDigits>(buttons, [&](const std::size_t display) {
        return not reachable_displays.insert(display).second;
    });

    return std::ranges::fold_left(reachable_displays, 0uz, std::plus{});
}

consteval {
    advent::part_one.is_solved_by(^^sum_reachable_displays, 3);
    advent::part_two.is_solved_by(^^sum_limited_displays,   4);
}

constexpr inline std::string_view example_data = (
    "[9] [*9] [/2] [1->9] [oct] [bksp]\n"
);

static_assert(advent::part_one() == 4268);

/*
    This assert exceeds the constexpr depth limits,
    and when those are lifted still takes forever
    to evaluate, but I pinky promise it would succeed.
*/
// static_assert(advent::part_two() == 35332647);

int main(int argc, char **argv) {
    return advent::solve_puzzles(argc, argv);
}
