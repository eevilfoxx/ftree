#pragma once

#include "domain/Person.hpp"
#include "domain/World.hpp"
#include "core/Random.hpp"

namespace ftree::simulation {

class DeathSystem {
public:
    static int processDeaths(domain::World& world, double mortality_a, double mortality_b, core::Random& random);

    static void killPerson(domain::World& world, domain::PersonId id);
};

}