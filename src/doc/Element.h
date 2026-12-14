#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace velo::doc {

struct Attribute {
    std::string name;
    std::string value;
    int line = 0;
};

struct Element {
    std::string name;
    std::vector<Attribute> attributes;
    std::vector<Element> children;
    std::string text;
    int line = 0;

    [[nodiscard]] const Attribute* findAttribute(std::string_view attributeName) const
    {
        for (const Attribute& attribute : attributes)
        {
            if (attribute.name == attributeName)
            {
                return &attribute;
            }
        }
        return nullptr;
    }

    [[nodiscard]] bool hasAttribute(std::string_view attributeName) const
    {
        return findAttribute(attributeName) != nullptr;
    }
};

struct Document {
    std::vector<Element> roots;
};

} // namespace velo::doc
