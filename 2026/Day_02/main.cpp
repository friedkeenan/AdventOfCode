import std;
import advent;

struct Waypoint {
    static constexpr auto Names = std::array{
        'r', 'o', 'y', 'g', 'b', 'v'
    };

    std::size_t _index = 0;

    /*
        Parsing to an optional is faster by
        about 1 microsecond instead of assuming
        we can always parse a waypoint and
        falling into 'std::unreachable' otherwise.
    */
    static constexpr auto Parse(const char name) -> std::optional<Waypoint> {
        for (const auto i : std::views::indices(Names.size())) {
            if (Names[i] == name) {
                return Waypoint{i};
            }
        }

        return std::nullopt;
    }

    constexpr auto index(this const Waypoint self) -> std::size_t {
        return self._index;
    }

    constexpr auto distance_to(this const Waypoint self, const Waypoint destination) -> std::size_t {
        return (
            (
                /*
                    Multiplying by the boolean expression
                    allows us to eliminate a branch, which
                    saves us roughly 1 microsecond.

                    Unfortunately, putting the boolean
                    in a variable doubles the solve time.
                */
                (destination.index() <= self.index()) * Names.size()

                + destination.index()
            )

            - self.index()
        );
    }
};

constexpr auto given_program_distance(std::string_view program) -> std::size_t {
    /* This isn't necessary but it seems to speed us up by some nanoseconds. */
    program.remove_suffix(1);

    auto origin = Waypoint{};

    std::size_t total_distance = 0;
    for (const char waypoint_name : program) {
        const auto waypoint = Waypoint::Parse(waypoint_name);

        /*
            NOTE: It's faster by about 100
            nanoseconds to not check this.

            I'll check it anyways.
        */
        if (not waypoint.has_value()) {
            break;
        }

        total_distance += origin.distance_to(*waypoint);

        origin = *waypoint;
    }

    return total_distance;
}

constexpr auto longest_program_distance(std::string_view program) -> std::size_t {
    /*
        Each waypoint contributes the max distance,
        except when it's the first one of its kind.

        In that case, it subtracts one from
        its contribution, and any unvisited
        waypoint kinds in between also subtract one.
    */

    program.remove_suffix(1);

    std::size_t longest_distance = Waypoint::Names.size() * program.size();

    /*
        We don't track whether the 'r' waypoint is visited,
        since it always contributes the maximum distance.
    */
    auto waypoints_visited = std::bitset<Waypoint::Names.size() - 1>();

    for (const char waypoint_name : program) {
        for (const auto i : std::views::indices(waypoints_visited.size())) {
            if (Waypoint::Names[i + 1] == waypoint_name) {
                waypoints_visited.set(i);

                break;
            }
        }
    }

    /*
        Visited waypoint kinds subtract one from their
        contribution. due to their first-visited one.
    */
    longest_distance -= waypoints_visited.count();

    /*
        Unvisited waypoint kinds also subtract one from
        the total distance, due to needing to step over
        them to get to a visited waypoint kind.
    */
    longest_distance -= (waypoints_visited.size() - waypoints_visited.count());

    /*
        However, unvisited waypoint kinds
        that don't need to be stepped over
        do not subtract any distance, so we
        correct our previous subtraction here.
    */
    longest_distance += std::countr_zero(waypoints_visited.to_ullong());

    return longest_distance;
}

consteval {
    advent::part_one.is_solved_by(^^given_program_distance);
    advent::part_two.is_solved_by(^^longest_program_distance);
}

static_assert(advent::part_one("obbvb\n")  == 16);
static_assert(advent::part_one("roygbv\n") == 11);
static_assert(advent::part_one("vbgyor\n") == 30);
static_assert(advent::part_one("vvvvvv\n") == 35);

static_assert(advent::part_two("rybryb\n")             == 32);
static_assert(advent::part_two("vrvbvg\n")             == 33);
static_assert(advent::part_two("groovyyoyo\n")         == 55);
static_assert(advent::part_two("roygbvroygbvroygbv\n") == 103);

int main(int argc, char **argv) {
    return advent::solve_puzzles(argc, argv);
}
