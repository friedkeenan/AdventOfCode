import std;
import advent;

struct Forest {
    static constexpr char Tree = '#';

    advent::string_view_grid _map;

    constexpr explicit Forest(const std::string_view map) : _map(map) {}

    constexpr auto _count_aligned_squares_at_top_left(this const Forest &self, const advent::vector_2d<std::size_t> coords) -> std::size_t {
        if (self._map[coords] != Tree) {
            return 0;
        }

        std::size_t result = 0;

        /* Anything over this will result in overruns when accessing the bottom corners. */
        auto max_x = std::min(coords.x() - coords.y() + self._map.height(), self._map.width());

        for (const auto x : std::views::iota(coords.x() + 1, max_x)) {
            if (self._map[x, coords.y()] != Tree) {
                continue;
            }

            const auto side_length = x - coords.x();

            const auto y = coords.y() + side_length;

            if (self._map[x, y] != Tree) {
                continue;
            }

            if (self._map[coords.x(), y] != Tree) {
                continue;
            }

            result += 1;
        }

        return result;
    }

    constexpr auto count_aligned_squares(this const Forest &self) -> std::size_t {
        std::size_t result = 0;

        for (const auto x : std::views::indices(self._map.width() - 1)) {
            for (const auto y : std::views::indices(self._map.height() - 1)) {
                result += self._count_aligned_squares_at_top_left({x, y});
            }
        }

        return result;
    }

    constexpr auto _count_any_squares_at_top_left(this const Forest &self, const advent::vector_2d<std::size_t> coords) -> std::size_t {
        if (self._map[coords] != Tree) {
            return 0;
        }

        std::size_t result = 0;

        /* NOTE: It's faster by a couple milliseconds to iterate over 'y' before 'x'. */
        for (const auto y : std::views::iota(coords.y(), self._map.height())) {
            for (const auto x : std::views::iota(coords.x() + 1, self._map.width())) {
                if (self._map[x, y] != Tree) {
                    continue;
                }

                const auto displacement = advent::vector_2d{x, y} - coords;

                /*
                    Bounds checks.

                    It might be possible to reduce the search
                    space based on these, but I gave up.
                */
                if (displacement.y() > x) {
                    continue;
                }

                if (y + displacement.x() >= self._map.height()) {
                    continue;
                }

                if (displacement.y() > coords.x()) {
                    continue;
                }

                if (coords.y() + displacement.x() >= self._map.height()) {
                    continue;
                }

                /* Corner checks. */
                if (self._map[x - displacement.y(), y + displacement.x()] != Tree) {
                    continue;
                }

                if (self._map[coords.x() - displacement.y(), coords.y() + displacement.x()] != Tree) {
                    continue;
                }

                result += 1;
            }
        }

        return result;
    }

    constexpr auto count_any_squares(this const Forest &self) -> std::size_t {
        std::size_t result = 0;

        for (const auto x : std::views::indices(self._map.width() - 1)) {
            for (const auto y : std::views::indices(self._map.height() - 1)) {
                result += self._count_any_squares_at_top_left({x, y});
            }
        }

        return result;
    }
};

constexpr auto count_aligned_forest_squares(const std::string_view map) -> std::size_t {
    const auto forest = Forest(map);

    return forest.count_aligned_squares();
}

constexpr auto count_any_forest_squares(const std::string_view map) -> std::size_t {
    const auto forest = Forest(map);

    return forest.count_any_squares();
}

consteval {
    advent::part_one.is_solved_by(^^count_aligned_forest_squares);
    advent::part_two.is_solved_by(^^count_any_forest_squares);
}

constexpr inline std::string_view one_aligned_square_0 = (
    "#...#\n"
    ".....\n"
    ".....\n"
    ".....\n"
    "#...#\n"
);

constexpr inline std::string_view one_aligned_square_1 = (
    ".#..#\n"
    ".....\n"
    ".....\n"
    ".#..#\n"
    ".....\n"
);

constexpr inline std::string_view one_aligned_square_2 = (
    ".....\n"
    ".....\n"
    ".##..\n"
    ".##..\n"
    ".....\n"
);

constexpr inline std::string_view one_aligned_square_3 = (
    "#.###\n"
    ".##.#\n"
    "##.##\n"
    ".#.#.\n"
    ".##.#\n"
);

static_assert(advent::part_one(one_aligned_square_0) == 1);
static_assert(advent::part_one(one_aligned_square_1) == 1);
static_assert(advent::part_one(one_aligned_square_2) == 1);
static_assert(advent::part_one(one_aligned_square_3) == 1);

constexpr inline std::string_view two_aligned_squares_0 = (
    "#..#\n"
    ".##.\n"
    ".##.\n"
    "#..#\n"
);

constexpr inline std::string_view two_aligned_squares_1 = (
    "#...#\n"
    ".....\n"
    "..#.#\n"
    ".....\n"
    "#.#.#\n"
);

constexpr inline std::string_view two_aligned_squares_2 = (
    "#...#..\n"
    ".......\n"
    "..#...#\n"
    ".......\n"
    "#...#..\n"
    ".......\n"
    "..#...#\n"
);

constexpr inline std::string_view two_aligned_squares_3 = (
    ".##..\n"
    ".##.#\n"
    ".....\n"
    "#.##.\n"
    "..##.\n"
);

static_assert(advent::part_one(two_aligned_squares_0) == 2);
static_assert(advent::part_one(two_aligned_squares_1) == 2);
static_assert(advent::part_one(two_aligned_squares_2) == 2);
static_assert(advent::part_one(two_aligned_squares_3) == 2);

constexpr inline std::string_view five_aligned_squares = (
    "#.#.#\n"
    ".....\n"
    "#.#.#\n"
    ".....\n"
    "#.#.#\n"
);

static_assert(advent::part_one(five_aligned_squares) == 5);

constexpr inline std::string_view thirty_aligned_squares = (
    "#####\n"
    "#####\n"
    "#####\n"
    "#####\n"
    "#####\n"
);

constexpr inline std::string_view one_any_square_0 = (
    "#...#\n"
    ".....\n"
    ".....\n"
    ".....\n"
    "#...#\n"
);

constexpr inline std::string_view one_any_square_1 = (
    ".#...\n"
    "....#\n"
    ".....\n"
    "#....\n"
    "...#.\n"
);

constexpr inline std::string_view one_any_square_2 = (
    "..#..\n"
    ".....\n"
    "#...#\n"
    ".....\n"
    "..#..\n"
);

constexpr inline std::string_view one_any_square_3 = (
    "....#..\n"
    ".......\n"
    "#......\n"
    ".......\n"
    "......#\n"
    ".......\n"
    "..#....\n"
);

static_assert(advent::part_two(one_any_square_0) == 1);
static_assert(advent::part_two(one_any_square_1) == 1);
static_assert(advent::part_two(one_any_square_2) == 1);
static_assert(advent::part_two(one_any_square_3) == 1);

constexpr inline std::string_view six_any_squares_0 = (
    "#..#..#\n"
    ".......\n"
    ".......\n"
    "#..#..#\n"
    ".......\n"
    ".......\n"
    "#..#..#\n"
);

constexpr inline std::string_view six_any_squares_1 = (
    "..#....\n"
    "....#..\n"
    ".#....#\n"
    "...#...\n"
    "#....#.\n"
    "..#....\n"
    "....#..\n"
);

static_assert(advent::part_two(six_any_squares_0) == 6);
static_assert(advent::part_two(six_any_squares_1) == 6);

constexpr inline std::string_view five_any_squares = (
    "#.###\n"
    ".##.#\n"
    "##.##\n"
    ".#.#.\n"
    ".##.#\n"
);

static_assert(advent::part_two(five_any_squares) == 5);

constexpr inline std::string_view one_hundred_and_ninety_six_any_squares = (
    "#######\n"
    "#######\n"
    "#######\n"
    "#######\n"
    "#######\n"
    "#######\n"
    "#######\n"
);

static_assert(advent::part_two(one_hundred_and_ninety_six_any_squares) == 196);

int main(int argc, char **argv) {
    return advent::solve_puzzles(argc, argv);
}
