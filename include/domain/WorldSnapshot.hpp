#pragma once

#include "domain/Person.hpp"
#include "domain/Family.hpp"

#include <vector>

namespace ftree::domain {

struct WorldSnapshot {
    std::vector<PersonData> people;
    std::vector<FamilyData> families;

    PersonId nextPersonId = 1;
    FamilyId nextFamilyId = 1;
};

} // namespace ftree::domain
