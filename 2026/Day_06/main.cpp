import std;
import advent;

struct LightGrid {
    using LightID = std::size_t;
    using Coords  = advent::vector_2d<advent::ssize_t>;

    std::flat_map<LightID, std::inplace_vector<LightID, 4>> _connections;

    template<advent::string_viewable_range Rng>
    constexpr explicit LightGrid(Rng &&rng) {
        for (std::string_view line : std::forward<Rng>(rng)) {
            if (line.empty()) {
                continue;
            }

            const auto origin_end = line.find_first_of('-');
            [[assume(origin_end != std::string_view::npos)]];

            const auto origin = advent::to_integral<LightID>(
                line.substr(0, origin_end)
            );

            line.remove_prefix(origin_end + 1);

            advent::split_for_each(line, ',', [&](const auto substr) {
                const auto destination = advent::to_integral<LightID>(substr);

                this->_connections.try_emplace(origin);
                this->_connections.try_emplace(destination);

                auto &origin_neighbors      = this->_connections.at(origin);
                auto &destination_neighbors = this->_connections.at(destination);

                origin_neighbors.push_back(destination);
                destination_neighbors.push_back(origin);
            });
        }
    }

    constexpr auto any_corner(this const LightGrid &self) -> LightID {
        return std::ranges::find_if(self._connections, [](const auto &item) {
            return item.second.size() <= 2;
        })->first;
    }

    constexpr auto move_along_border(this const LightGrid &self, LightID id, const std::size_t distance) -> LightID {
        [[assume(self._connections.at(id).size() < 4)]];

        auto prev_id = id;
        for (auto _ : std::views::indices(distance)) {
            const auto next_id = *std::ranges::find_if(self._connections.at(id), [&](const auto neighbor) {
                if (neighbor == prev_id) {
                    return false;
                }

                return self._connections.at(neighbor).size() < 4;
            });

            prev_id = id;
            id = next_id;
        }

        return id;
    }

    constexpr auto destructive_spiral_to_center(this LightGrid &self) -> LightID {
        auto id = self.any_corner();

        while (true) {
            if (self._connections.size() == 1) {
                return self._connections.keys().front();
            }

            auto it = self._connections.find(id);
            [[assume(it != self._connections.end())]];

            const auto next_id_it = std::ranges::find_if(it->second, [&](const auto neighbor) {
                const auto it = self._connections.find(neighbor);
                if (it == self._connections.end()) {
                    return false;
                }

                return it->second.size() < 4;
            });

            if (next_id_it == it->second.end()) {
                self._connections.erase(it);

                for (auto [_, destinations] : self._connections) {
                    std::erase_if(destinations, [&](const auto destination) {
                        return not self._connections.contains(destination);
                    });
                }

                id = self.any_corner();

                continue;
            }

            id = *next_id_it;

            self._connections.erase(it);
        }
    }

    constexpr auto side_length(this const LightGrid &self) -> std::size_t {
        return advent::floor_sqrt(self._connections.size());
    }

    constexpr auto distance_between(this const LightGrid &self, const LightID source, const LightID destination) -> advent::ssize_t {
        if (source == destination) {
            return 0;
        }

        /* We use a breadth-first-search to find the distance. */

        std::flat_set<LightID> explored = {source};

        struct SearchInfo {
            LightID id;
            advent::ssize_t distance;
        };

        std::vector<SearchInfo> to_search = {
            SearchInfo{source, 0}
        };

        /* We assume we'll always find the destination. */
        while (true) {
            const auto [id, distance] = to_search.front();
            to_search.erase(to_search.begin());

            for (const auto neighbor : self._connections.at(id)) {
                if (neighbor == destination) {
                    return distance + 1;
                }

                if (not explored.contains(neighbor)) {
                    explored.insert(neighbor);

                    to_search.emplace_back(neighbor, distance + 1);
                }
            }
        }
    }

    struct LocalCoordsBasis {
        LightID origin_id;
        LightID next_corner_id;

        advent::ssize_t side_length;

        constexpr auto with_origin_at_center(this const LocalCoordsBasis &self, const Coords coords) -> Coords {
            const auto displacement = (self.side_length - 1) / 2;

            return {coords.x() - displacement, coords.y() - displacement};
        }
    };

    constexpr auto local_coords_basis(this const LightGrid &self) -> LocalCoordsBasis {
        /* We just pick some corner and decide that it's the origin. */
        const auto origin_id = self.any_corner();

        const auto side_length = self.side_length();

        return {
            .origin_id      = origin_id,
            .next_corner_id = self.move_along_border(origin_id, side_length - 1),
            .side_length    = static_cast<advent::ssize_t>(side_length)
        };
    }

    constexpr auto local_coords_of(this const LightGrid &self, const LightID target, const LocalCoordsBasis &basis) -> Coords {
        /*
            The local coords are derived from
            the intersection of the manhattan
            distance diamonds that radiate out
            from the adjacent corners, which
            we know must be in the coordinate
            region bounded by the side length.
        */

        const auto origin_distance = self.distance_between(basis.origin_id,      target);
        const auto next_distance   = self.distance_between(basis.next_corner_id, target);

        const auto x = (basis.side_length + origin_distance - next_distance - 1) / 2;

        return {x, origin_distance - x};
    }
};

template<advent::string_viewable_range Rng>
constexpr auto find_middle_light_id(Rng &&rng) -> LightGrid::LightID {
    auto grid = LightGrid(std::forward<Rng>(rng));

    return grid.destructive_spiral_to_center();
}

template<
    LightGrid::LightID Target,
    LightGrid::Coords  OneCoords,
    LightGrid::Coords  TwoCoords,
    LightGrid::Coords  ThreeCoords,

    advent::string_viewable_range Rng
>
constexpr auto find_coords_of_target(Rng &&rng) -> LightGrid::Coords {
    /* I don't like this code but I'm over it. */

    const auto grid = LightGrid(std::forward<Rng>(rng));

    const auto basis = grid.local_coords_basis();

    auto local_anchors = std::array{
        grid.local_coords_of(1, basis),
        grid.local_coords_of(2, basis),
        grid.local_coords_of(3, basis)
    };

    std::ranges::transform(local_anchors, local_anchors.begin(), [&](auto coords) {
        return basis.with_origin_at_center(coords);
    });

    auto local_target = basis.with_origin_at_center(
        grid.local_coords_of(Target, basis)
    );

    const auto check_displacements = [&]() {
        return (
            (local_anchors[0] - local_anchors[1]) == (OneCoords - TwoCoords)

            and (local_anchors[0] - local_anchors[2]) == (OneCoords - ThreeCoords)

            and (local_anchors[1] - local_anchors[2]) == (TwoCoords - ThreeCoords)
        );
    };

    const auto rotate_all = [&]() {
        std::ranges::transform(local_anchors, local_anchors.begin(), [](auto coords) {
            return coords.rotate_90_clockwise();
        });

        local_target = local_target.rotate_90_clockwise();
    };

    const auto flip_horizontal_all = [&]() {
        std::ranges::transform(local_anchors, local_anchors.begin(), [](auto coords) {
            return coords.flip(advent::dimension::x);
        });

        local_target = local_target.flip(advent::dimension::x);
    };

    const auto flip_vertical_all = [&]() {
        std::ranges::transform(local_anchors, local_anchors.begin(), [](auto coords) {
            return coords.flip(advent::dimension::y);
        });

        local_target = local_target.flip(advent::dimension::y);
    };

    const auto global_target = [&]() {
        return local_target + (OneCoords - local_anchors[0]);
    };

    /* We manually go through each orientation exactly once. */

    if (check_displacements()) {
        return global_target();
    }

    flip_horizontal_all();
    if (check_displacements()) {
        return global_target();
    }

    rotate_all();
    if (check_displacements()) {
        return global_target();
    }

    flip_horizontal_all();
    if (check_displacements()) {
        return global_target();
    }

    flip_vertical_all();
    if (check_displacements()) {
        return global_target();
    }

    flip_horizontal_all();
    if (check_displacements()) {
        return global_target();
    }

    rotate_all();
    if (check_displacements()) {
        return global_target();
    }

    flip_horizontal_all();

    /* The last orientation must be correct. */
    return global_target();
}

consteval {
    advent::part_one.is_solved_by(^^find_middle_light_id);

    /*
        NOTE: We end up printing out '(X, Y)',
        even though what we input is just 'X,Y'.

        I'm lazy and there's precedent for this
        with Day 10 Part 2 of 2022 anyways.
    */
    advent::part_two.is_solved_by(
        ^^find_coords_of_target,

        2026,
        advent::vector_2d{47z, 30z},
        advent::vector_2d{29z, 59z},
        advent::vector_2d{56z, 35z}
    );
}

constexpr inline std::string_view example_data = (
    "7-8\n"
    "6-9,8\n"
    "1-4,6\n"
    "5-7,6,2\n"
    "9-2,4\n"
    "3-1\n"
    "8-3\n"
);

static_assert(advent::part_one() == 6);

static_assert(
    advent::part_two.with_template_args<
        7,
        advent::vector_2d{11z, 20z},
        advent::vector_2d{10z, 22z},
        advent::vector_2d{12z, 20z}
    >()

    == advent::vector_2d{12z, 22z}
);

int main(int argc, char **argv) {
    return advent::solve_puzzles(argc, argv);
}
