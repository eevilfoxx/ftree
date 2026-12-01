#pragma once

#include "domain/Person.hpp"
#include "domain/World.hpp"
#include "core/Random.hpp"

namespace ftree::simulation {

class PregnancySystem {
public:
    static bool tryConceive(domain::World& world,
                            domain::PersonId motherId,
                            domain::PersonId fatherId,
                            double baseConceptionProbability,
                            core::Random& random);

    static bool canConceive(const domain::PersonData& person);
};

}