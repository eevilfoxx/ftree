#pragma once

#include "domain/Person.hpp"
#include "domain/World.hpp"
#include "core/Random.hpp"
#include <core/NameDatabase.hpp>

#include <string>

namespace ftree::simulation {

class BirthSystem {
public:
    static int processBirths(domain::World& world,
                             double probTriple,
                             double probTwin,
                             core::NameDatabase& nameDb,
                             core::Random& random);

    static domain::PersonId giveBirth(domain::World& world,
                                       domain::PersonId motherId,
                                       const std::string& surname,
                                       core::NameDatabase& nameDb,
                                       core::Random& random);

    static void resetPregnancy(domain::World& world, domain::PersonId motherId);
};

} // namespace ftree::simulation