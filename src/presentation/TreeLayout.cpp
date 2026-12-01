
#include "presentation/TreeLayout.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

namespace ftree::presentation {
namespace {

constexpr float NODE_WIDTH = 60.0f;
constexpr float NODE_HEIGHT = 40.0f;

struct FamilyUnit {
    std::vector<PersonId> members;
    std::vector<int> children;

    int generation = 0;

    float width = 0.0f;
    float x = 0.0f;

    int state = 0;
};

using CoupleKey = std::pair<PersonId, PersonId>;

CoupleKey makeCoupleKey(PersonId a, PersonId b)
{
    if (a > b) {
        std::swap(a, b);
    }

    return {a, b};
}

} // namespace

std::vector<LayoutNode> calculateTreeLayout(
    const std::vector<PersonDisplay>& people,
    const std::vector<FamilyDisplay>& families,
    float horizontalSpacing,
    float verticalSpacing
) {
    if (!std::isfinite(horizontalSpacing) ||
        !std::isfinite(verticalSpacing) ||
        horizontalSpacing < 0.0f ||
        verticalSpacing < 0.0f) {
        return {};
    }

    if (people.empty()) {
        return {};
    }

    std::unordered_map<PersonId, const PersonDisplay*> peopleById;

    for (const auto& person : people) {
        if (person.id != 0) {
            peopleById.emplace(person.id, &person);
        }
    }

    if (peopleById.empty()) {
        return {};
    }

    // Создаём семейные блоки.
    std::vector<FamilyUnit> units;
    std::unordered_map<PersonId, int> personToUnit;
    std::map<CoupleKey, int> coupleToUnit;

    for (const auto& family : families) {
        const PersonId mother = family.motherId;
        const PersonId father = family.fatherId;

        if (mother == 0 || father == 0 || mother == father) {
            continue;
        }

        if (!peopleById.count(mother) ||
            !peopleById.count(father)) {
            continue;
        }

        const CoupleKey key = makeCoupleKey(mother, father);

        if (coupleToUnit.count(key)) {
            continue;
        }

        const int index = static_cast<int>(units.size());

        FamilyUnit unit;
        unit.members = {mother, father};

        unit.generation = std::max(
            0,
            std::min(
                peopleById.at(mother)->generationLevel,
                peopleById.at(father)->generationLevel
            )
        );

        units.push_back(std::move(unit));

        coupleToUnit.emplace(key, index);

        personToUnit.emplace(mother, index);
        personToUnit.emplace(father, index);
    }

    // Люди без активной семьи становятся отдельными блоками.
    for (const auto& person : people) {
        if (person.id == 0 ||
            personToUnit.count(person.id)) {
            continue;
        }

        const int index = static_cast<int>(units.size());

        FamilyUnit unit;
        unit.members.push_back(person.id);
        unit.generation = std::max(0, person.generationLevel);

        units.push_back(std::move(unit));
        personToUnit.emplace(person.id, index);
    }

    // Строим связи между родительскими и дочерними блоками.
    std::vector<bool> hasParent(units.size(), false);

    auto addChild = [&](int parentIndex, int childIndex) {
        if (parentIndex == childIndex ||
            parentIndex < 0 ||
            childIndex < 0) {
            return;
        }

        auto& children = units[parentIndex].children;

        if (std::find(
                children.begin(),
                children.end(),
                childIndex
            ) == children.end()) {
            children.push_back(childIndex);
            hasParent[childIndex] = true;
        }
    };

    // Основной источник связей — данные семей.
    for (const auto& family : families) {
        const auto parentIt = coupleToUnit.find(
            makeCoupleKey(family.motherId, family.fatherId)
        );

        if (parentIt == coupleToUnit.end()) {
            continue;
        }

        const int parentIndex = parentIt->second;

        for (PersonId childId : family.childrenIds) {
            const auto childIt = personToUnit.find(childId);

            if (childIt == personToUnit.end()) {
                continue;
            }

            addChild(parentIndex, childIt->second);
        }
    }

    // Дополняем связи по биологическим родителям.
    for (const auto& person : people) {
        const auto childIt = personToUnit.find(person.id);

        if (childIt == personToUnit.end()) {
            continue;
        }

        const int childIndex = childIt->second;

        if (hasParent[childIndex]) {
            continue;
        }

        const auto motherIt = personToUnit.find(person.motherId);
        const auto fatherIt = personToUnit.find(person.fatherId);

        int parentIndex = -1;

        if (motherIt != personToUnit.end() &&
            fatherIt != personToUnit.end() &&
            motherIt->second == fatherIt->second) {
            parentIndex = motherIt->second;
        }
        else if (motherIt != personToUnit.end()) {
            parentIndex = motherIt->second;
        }
        else if (fatherIt != personToUnit.end()) {
            parentIndex = fatherIt->second;
        }

        if (parentIndex >= 0) {
            addChild(parentIndex, childIndex);
        }
    }

    // Стабильный порядок детей.
    for (auto& unit : units) {
        std::sort(
            unit.children.begin(),
            unit.children.end()
        );

        unit.children.erase(
            std::unique(
                unit.children.begin(),
                unit.children.end()
            ),
            unit.children.end()
        );
    }

    const float nodeStep = NODE_WIDTH + horizontalSpacing;
    const float childSpacing = horizontalSpacing;

    // Расчёт ширины поддеревьев снизу вверх.
    auto calculateWidth = [&](auto&& self, int index) -> float {
        auto& unit = units[index];

        if (unit.state == 2) {
            return unit.width;
        }

        if (unit.state == 1) {
            return nodeStep;
        }

        unit.state = 1;

        const float ownWidth =
            static_cast<float>(unit.members.size()) * nodeStep
            - horizontalSpacing;

        float childrenWidth = 0.0f;
        int validChildren = 0;

        for (int childIndex : unit.children) {
            if (units[childIndex].state == 1) {
                continue;
            }

            childrenWidth += self(self, childIndex);
            ++validChildren;
        }

        if (validChildren > 1) {
            childrenWidth +=
                static_cast<float>(validChildren - 1) * childSpacing;
        }

        unit.width = std::max(ownWidth, childrenWidth);
        unit.state = 2;

        return unit.width;
    };

    for (int i = 0; i < static_cast<int>(units.size()); ++i) {
        calculateWidth(calculateWidth, i);
    }

    // Корневые блоки — те, у которых нет родителей.
    std::vector<int> roots;

    for (int i = 0; i < static_cast<int>(units.size()); ++i) {
        if (!hasParent[i]) {
            roots.push_back(i);
        }
    }

    // Стабильный порядок корней.
    std::sort(roots.begin(), roots.end());

    std::vector<LayoutNode> result;
    result.reserve(peopleById.size());

    std::vector<bool> placed(units.size(), false);

    // Динамический расчёт вертикальных координат поколений.
    std::map<int, float> generationY;
    std::map<int, float> generationHeights;

    for (const auto& [id, person] : peopleById) {
        (void)id;

        const int generation = std::max(0, person->generationLevel);
        generationHeights[generation] = NODE_HEIGHT;
    }

    float currentY = 0.0f;

    for (auto it = generationHeights.begin();
        it != generationHeights.end();
        ++it) {

        const int generation = it->first;
        const float height = it->second;

        generationY[generation] = currentY;

        float extraSpacing = 0.0f;

        for (const auto& unit : units) {
            if (unit.generation != generation) {
                continue;
            }

            if (unit.children.size() > 2) {
                const float requiredSpacing =
                    static_cast<float>(unit.children.size() - 2) * 15.0f;

                extraSpacing = std::max(
                    extraSpacing,
                    requiredSpacing
                );
            }
        }

        currentY += height + verticalSpacing + extraSpacing;
    }

    // Размещение дерева сверху вниз.
    auto placeUnit = [&](auto&& self, int index, float left) -> void {
        if (placed[index]) {
            return;
        }

        placed[index] = true;

        auto& unit = units[index];

        const float ownWidth =
            static_cast<float>(unit.members.size()) * nodeStep
            - horizontalSpacing;

        const float memberOffset = (unit.width - ownWidth) / 2.0f;

        const float memberStart = left + memberOffset;

        // Размещаем людей текущего семейного блока.
        for (std::size_t i = 0; i < unit.members.size(); ++i) {
            const PersonId id = unit.members[i];

            const auto personIt = peopleById.find(id);

            if (personIt == peopleById.end()) {
                continue;
            }

            const int generation = std::max(
                0,
                personIt->second->generationLevel
            );

            const auto yIt = generationY.find(generation);

            if (yIt == generationY.end()) {
                continue;
            }

            LayoutNode node;

            node.id = id;
            node.x = memberStart + static_cast<float>(i) * nodeStep;
            node.y = yIt->second;
            node.width = NODE_WIDTH;
            node.height = NODE_HEIGHT;

            result.push_back(node);
        }

        // Рассчитываем ширину дочерних ветвей.
        float childrenWidth = 0.0f;
        int validChildren = 0;

        for (int childIndex : unit.children) {
            if (placed[childIndex]) {
                continue;
            }

            childrenWidth += units[childIndex].width;
            ++validChildren;
        }

        if (validChildren == 0) {
            return;
        }

        childrenWidth +=
            static_cast<float>(validChildren - 1) * childSpacing;

        // Центрируем дочерние ветви относительно родителей.
        float childX = left + (unit.width - childrenWidth) / 2.0f;

        for (int childIndex : unit.children) {
            if (placed[childIndex]) {
                continue;
            }

            self(self, childIndex, childX);

            childX += units[childIndex].width + childSpacing;
        }
    };
    // Размещаем независимые деревья.
    float rootX = 0.0f;

    for (int rootIndex : roots) {
        placeUnit(placeUnit, rootIndex, rootX);
        rootX += units[rootIndex].width + horizontalSpacing * 2.0f;
    }

    // Обрабатываем оставшиеся блоки, например при циклических связях.
    for (int i = 0; i < static_cast<int>(units.size()); ++i) {
        if (!placed[i]) {
            placeUnit(placeUnit, i, rootX);
            rootX += units[i].width + horizontalSpacing * 2.0f;
        }
    }

    std::sort(
        result.begin(),
        result.end(),
        [](const LayoutNode& a, const LayoutNode& b) {
            return a.id < b.id;
        }
    );

    return result;
}

} // namespace ftree::presentation
