#pragma once

#include "domain/Person.hpp"
#include "domain/World.hpp"

namespace ftree::simulation {

class AgingSystem {
public:
    static void ageAllLiving(domain::World& world);

    static void agePerson(domain::World& world, domain::PersonId id);
};

} // namespace ftree::simulation
