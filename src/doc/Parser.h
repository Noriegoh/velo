#pragma once

#include "doc/Element.h"

#include <string_view>

namespace velo::doc {

Document parse(std::string_view source, std::string_view sourceName = "<document>");

} // namespace velo::doc
