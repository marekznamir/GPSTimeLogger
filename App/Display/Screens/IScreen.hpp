#pragma once

#include <cstddef>
#include <cstdint>

namespace Display {

template <typename T>
class IScreen {
public:
    IScreen() = default;
    void draw();
};

}