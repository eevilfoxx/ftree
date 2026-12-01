
#include <gtest/gtest.h>

#include "presentation/TreeLayout.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace {

using namespace ftree::presentation;

PersonDisplay makePerson(
    PersonId id,
    int generation,
    PersonId motherId = 0,
    PersonId fatherId = 0
) {
    PersonDisplay person;
    person.id = id;
    person.generationLevel = generation;
    person.motherId = motherId;
    person.fatherId = fatherId;
    return person;
}

FamilyDisplay makeFamily(
    FamilyId id,
    PersonId motherId,
    PersonId fatherId
) {
    FamilyDisplay family;
    family.id = id;
    family.motherId = motherId;
    family.fatherId = fatherId;
    return family;
}

const LayoutNode& findNode(
    const std::vector<LayoutNode>& nodes,
    PersonId id
) {
    const auto it = std::find_if(
        nodes.begin(),
        nodes.end(),
        [id](const LayoutNode& node) {
            return node.id == id;
        }
    );

    if (it == nodes.end()) {
        throw std::runtime_error("Layout node not found");
    }

    return *it;
}

bool sameCoordinates(
    const LayoutNode& a,
    const LayoutNode& b
) {
    return std::abs(a.x - b.x) < 0.001f
        && std::abs(a.y - b.y) < 0.001f;
}

// -----------------------------------------------------------------------------
// Basic layout
// -----------------------------------------------------------------------------

TEST(TreeLayoutTest, EmptyPeopleProducesEmptyLayout) {
    const auto result = calculateTreeLayout({}, {});

    EXPECT_TRUE(result.empty());
}

TEST(TreeLayoutTest, CreatesExactlyOneNodeForEachPerson) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2)
    };

    const auto result = calculateTreeLayout(people, {});

    ASSERT_EQ(result.size(), people.size());

    for (const auto& person : people) {
        EXPECT_NO_THROW(findNode(result, person.id));
    }
}

TEST(TreeLayoutTest, DoesNotCreateDuplicateNodes) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2)
    };

    const auto result = calculateTreeLayout(people, {});

    std::unordered_map<PersonId, int> occurrences;

    for (const auto& node : result) {
        ++occurrences[node.id];
    }

    for (const auto& person : people) {
        EXPECT_EQ(occurrences[person.id], 1);
    }
}

// -----------------------------------------------------------------------------
// Generations
// -----------------------------------------------------------------------------

TEST(TreeLayoutTest, PlacesGenerationsAtDifferentVerticalLevels) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2),
        makePerson(4, 2, 3)
    };

    const auto result = calculateTreeLayout(
        people,
        {},
        80.0f,
        100.0f
    );

    ASSERT_EQ(result.size(), 4u);

    const float generation0Y = findNode(result, 1).y;
    const float generation1Y = findNode(result, 3).y;
    const float generation2Y = findNode(result, 4).y;

    EXPECT_LT(generation0Y, generation1Y);
    EXPECT_LT(generation1Y, generation2Y);
}

TEST(TreeLayoutTest, PlacesChildrenBelowTheirParents) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2),
        makePerson(4, 1, 1, 2)
    };

    const auto result = calculateTreeLayout(people, {});

    ASSERT_EQ(result.size(), 4u);

    const float parentY = findNode(result, 1).y;

    EXPECT_GT(findNode(result, 3).y, parentY);
    EXPECT_GT(findNode(result, 4).y, parentY);
}

TEST(TreeLayoutTest, SupportsDynamicGenerationSpacing) {
    std::vector<PersonDisplay> smallFamily = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2),
        makePerson(4, 1, 1, 2)
    };

    std::vector<PersonDisplay> largeFamily = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2),
        makePerson(4, 1, 1, 2),
        makePerson(5, 1, 1, 2),
        makePerson(6, 1, 1, 2)
    };

    const auto smallResult = calculateTreeLayout(
        smallFamily,
        {},
        80.0f,
        100.0f
    );

    const auto largeResult = calculateTreeLayout(
        largeFamily,
        {},
        80.0f,
        100.0f
    );

    ASSERT_EQ(smallResult.size(), smallFamily.size());
    ASSERT_EQ(largeResult.size(), largeFamily.size());

    const float smallGap =
        findNode(smallResult, 3).y -
        findNode(smallResult, 1).y;

    const float largeGap =
        findNode(largeResult, 3).y -
        findNode(largeResult, 1).y;

    EXPECT_GT(smallGap, 0.0f);
    EXPECT_GT(largeGap, 0.0f);
}

// -----------------------------------------------------------------------------
// Partners and families
// -----------------------------------------------------------------------------

TEST(TreeLayoutTest, PlacesPartnersNextToEachOther) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 0)
    };

    std::vector<FamilyDisplay> families = {
        makeFamily(1, 1, 3)
    };

    const auto result = calculateTreeLayout(people, families);

    ASSERT_EQ(result.size(), 3u);

    const auto& first = findNode(result, 1);
    const auto& second = findNode(result, 3);
    const auto& unrelated = findNode(result, 2);

    EXPECT_FLOAT_EQ(first.y, second.y);

    const float partnerDistance =
        std::abs(first.x - second.x);

    const float unrelatedDistance =
        std::abs(first.x - unrelated.x);

    EXPECT_LT(partnerDistance, unrelatedDistance);
}

TEST(TreeLayoutTest, HandlesFamilyWithMissingPartner) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0),
        makePerson(2, 0)
    };

    std::vector<FamilyDisplay> families = {
        makeFamily(1, 1, 999)
    };

    const auto result = calculateTreeLayout(people, families);

    EXPECT_EQ(result.size(), 2u);
}

TEST(TreeLayoutTest, KeepsSiblingsInDeterministicOrder) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2),
        makePerson(4, 1, 1, 2),
        makePerson(5, 1, 1, 2)
    };

    const auto result = calculateTreeLayout(people, {});

    ASSERT_EQ(result.size(), 5u);

    EXPECT_LT(findNode(result, 3).x, findNode(result, 4).x);
    EXPECT_LT(findNode(result, 4).x, findNode(result, 5).x);
}

// -----------------------------------------------------------------------------
// Determinism
// -----------------------------------------------------------------------------

TEST(TreeLayoutTest, ProducesSameCoordinatesRegardlessOfInputOrder) {
    std::vector<PersonDisplay> peopleA = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2),
        makePerson(4, 1, 1, 2)
    };

    std::vector<PersonDisplay> peopleB = {
        makePerson(4, 1, 1, 2),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2),
        makePerson(1, 0)
    };

    const auto resultA = calculateTreeLayout(peopleA, {});
    const auto resultB = calculateTreeLayout(peopleB, {});

    ASSERT_EQ(resultA.size(), resultB.size());

    for (const auto& nodeA : resultA) {
        const auto& nodeB = findNode(resultB, nodeA.id);

        EXPECT_FLOAT_EQ(nodeA.x, nodeB.x);
        EXPECT_FLOAT_EQ(nodeA.y, nodeB.y);
    }
}

// -----------------------------------------------------------------------------
// Spacing and validation
// -----------------------------------------------------------------------------

TEST(TreeLayoutTest, RejectsNegativeSpacing) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0)
    };

    EXPECT_TRUE(
        calculateTreeLayout(people, {}, -10.0f, 100.0f).empty()
    );

    EXPECT_TRUE(
        calculateTreeLayout(people, {}, 80.0f, -10.0f).empty()
    );
}

TEST(TreeLayoutTest, NodesDoNotOverlapHorizontally) {
    std::vector<PersonDisplay> people;

    for (PersonId id = 1; id <= 10; ++id) {
        people.push_back(makePerson(id, 0));
    }

    const auto result = calculateTreeLayout(
        people,
        {},
        20.0f,
        100.0f
    );

    ASSERT_EQ(result.size(), 10u);

    for (std::size_t i = 0; i < result.size(); ++i) {
        for (std::size_t j = i + 1; j < result.size(); ++j) {
            const auto& a = result[i];
            const auto& b = result[j];

            const bool overlapX =
                a.x < b.x + b.width &&
                b.x < a.x + a.width;

            const bool overlapY =
                a.y < b.y + b.height &&
                b.y < a.y + a.height;

            EXPECT_FALSE(overlapX && overlapY)
                << "Nodes " << a.id << " and " << b.id
                << " overlap";
        }
    }
}

TEST(TreeLayoutTest, NodesHavePositiveDimensions) {
    std::vector<PersonDisplay> people = {
        makePerson(1, 0),
        makePerson(2, 0),
        makePerson(3, 1, 1, 2)
    };

    const auto result = calculateTreeLayout(people, {});

    ASSERT_EQ(result.size(), 3u);

    for (const auto& node : result) {
        EXPECT_GT(node.width, 0.0f);
        EXPECT_GT(node.height, 0.0f);
    }
}

} // namespace
