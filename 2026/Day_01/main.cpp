import std;
import advent;

struct CountedID {
    std::size_t id;
    std::size_t count;
};

template<advent::string_viewable_range Rng>
constexpr auto count_ids(Rng &&rng) -> std::vector<CountedID> {
    std::vector<CountedID> result;

    for (const std::string_view line : std::forward<Rng>(rng)) {
        if (line.empty()) {
            continue;
        }

        auto id = advent::to_integral<std::size_t>(line);

        auto it = std::ranges::find(result, id, &CountedID::id);
        if (it == result.end()) {
            result.emplace_back(advent::to_integral<std::size_t>(line), 1);

            continue;
        }

        ++it->count;
    }

    return result;
}

template<std::size_t NumMostCommon, advent::string_viewable_range Rng>
constexpr auto common_id_product(Rng &&rng) -> std::size_t {
    auto counted_ids = count_ids(std::forward<Rng>(rng));

    auto most_common = advent::max_elements<NumMostCommon>(
        counted_ids, {}, &CountedID::count
    );

    [[assume(most_common.size() == NumMostCommon)]];

    return std::ranges::fold_left(most_common, 1uz, [](auto progress, auto counted) {
        return progress * counted.id;
    });
}

template<std::size_t NumLeastCommon, advent::string_viewable_range Rng>
constexpr auto uncommon_id_product(Rng &&rng) -> std::size_t {
    auto counted_ids = count_ids(std::forward<Rng>(rng));

    auto least_common = advent::min_elements<NumLeastCommon>(
        counted_ids, {}, &CountedID::count
    );

    [[assume(least_common.size() == NumLeastCommon)]];

    return std::ranges::fold_left(least_common, 1uz, [](auto progress, auto counted) {
        return progress * counted.id;
    });
}

consteval {
    advent::part_one.is_solved_by(^^common_id_product,   3);
    advent::part_two.is_solved_by(^^uncommon_id_product, 3);
}

constexpr inline std::string_view example_data = (
    "57\n"
    "57\n"
    "55\n"
    "57\n"
    "76\n"
    "78\n"
    "57\n"
    "45\n"
    "43\n"
    "78\n"
    "43\n"
    "76\n"
    "43\n"
    "78\n"
    "57\n"
    "45\n"
    "57\n"
    "76\n"
    "43\n"
    "43\n"
    "76\n"
);

static_assert(advent::part_one() == 186276);
static_assert(advent::part_two() == 193050);

int main(int argc, char **argv) {
    return advent::solve_puzzles(argc, argv);
}
