import std;
import advent;

struct Barcode {
    static constexpr char Wildcard = '?';

    std::string_view _colors;

    constexpr auto _check_cyclable_at(this const Barcode self, std::size_t index, std::size_t cycle_size) -> bool {
        auto required_color = self._colors[index];

        for (auto cycled_index = index; cycled_index < self._colors.size(); cycled_index += cycle_size) {
            if (self._colors[cycled_index] == Wildcard) {
                continue;
            }

            if (required_color == Wildcard) {
                required_color = self._colors[cycled_index];

                continue;
            }

            if (self._colors[cycled_index] != required_color) {
                return false;
            }
        }

        return true;
    }

    constexpr auto _check_cyclable(this const Barcode self, std::size_t cycle_size) -> bool {
        for (const auto i : std::views::indices(cycle_size)) {
            if (not self._check_cyclable_at(i, cycle_size)) {
                return false;
            }
        }

        return true;
    }

    constexpr auto min_instructions(this const Barcode self) -> std::size_t {
        for (const auto cycle_size : std::views::iota(1uz, self._colors.size())) {
            if (self._check_cyclable(cycle_size)) {
                return cycle_size;
            }
        }

        return self._colors.size();
    }
};

template<advent::string_viewable_range Rng>
constexpr auto count_separated_minimum_instructions(Rng &&rng) -> std::size_t {
    std::size_t total = 0;

    for (const std::string_view line : std::forward<Rng>(rng)) {
        if (line.empty()) {
            continue;
        }

        const auto barcode = Barcode{line};

        total += barcode.min_instructions();
    }

    return total;
}

constexpr auto count_conjoined_minimum_instructions(std::string barcode) -> std::size_t {
    std::erase(barcode, '\n');

    return Barcode{barcode}.min_instructions();
}

consteval {
    advent::part_one.is_solved_by(^^count_separated_minimum_instructions);
    advent::part_two.is_solved_by(^^count_conjoined_minimum_instructions);
}

constexpr inline std::string_view separated_data = (
    "rgbrgbrgbr\n"
    "?rv\n"
    "o??v???y\n"
    "??bg?v??\n"
    "??b?????\n"
    "???\n"
);

static_assert(advent::part_one(separated_data) == 16);

constexpr inline std::string_view conjoined_data = (
    "rro??\n"
    "?g\n"
    "?g???\n"
    "??r?????\n"
    "??g?\n"
    "??\n"
    "yy?v?o\n"
    "???v\n"
    "b?g??\n"
    "?y??v?or\n"
    "????r?o\n"
    "??\n"
    "?????\n"
    "?r??v?r\n"
);

static_assert(advent::part_two(std::string(conjoined_data)) == 16);

int main(int argc, char **argv) {
    return advent::solve_puzzles(argc, argv);
}
