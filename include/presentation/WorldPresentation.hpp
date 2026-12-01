
#pragma once

#include "domain/World.hpp"
#include "presentation/FamilyDisplay.hpp"
#include "presentation/PersonDisplay.hpp"

#include <vector>

namespace ftree::presentation {

class WorldPresentation {
public:
    static std::vector<PersonDisplay> getAllPeople(
        const domain::World& world
    );

    static std::vector<FamilyDisplay> getAllFamilies(
        const domain::World& world
    );

    static std::vector<domain::PersonId> getLivingPeopleIds(
        const domain::World& world
    );

    static std::vector<domain::PersonId> getFamilyMembers(
        const domain::World& world,
        domain::FamilyId familyId
    );

    static PersonDisplay getPersonData(
        const domain::World& world,
        domain::PersonId id
    );
};

} // namespace ftree::presentation
